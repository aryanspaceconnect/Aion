#ifndef ALETHEIA_PAGE_MANAGER_H
#define ALETHEIA_PAGE_MANAGER_H

#include <cstdint>
#include <string>
#include <vector>
#include <unordered_map>
#include <list>
#include <mutex>
#include <shared_mutex>
#include <fcntl.h>
#include <unistd.h>
#include <sys/stat.h>
#include <sys/types.h>
#include <stdexcept>
#include <cstring>
#include <iostream>
#include <atomic>
#include <memory>
#include <thread>
#include <condition_variable>
#include "../../libaion/include/AionMemory.h"

namespace aion {
namespace storage {

    const size_t PAGE_SIZE = 4096;
    const size_t HUGE_PAGE_SIZE = 2 * 1024 * 1024; // 2MB
    const size_t CHECKSUM_OFFSET = PAGE_SIZE - 4;
    using PageID = uint32_t;
    const PageID INVALID_PAGE_ID = 0xFFFFFFFF;

    struct Frame {
        void* data;
        PageID page_id;
        bool dirty;
        uint32_t pin_count;
        std::shared_mutex* latch;

        Frame() : data(nullptr), page_id(INVALID_PAGE_ID), dirty(false), pin_count(0), latch(new std::shared_mutex()) {}
        ~Frame() { if(latch) delete latch; }
        Frame(const Frame&) = delete;
        Frame& operator=(const Frame&) = delete;
    };

    /**
     * @brief A Single Shard of the Buffer Pool.
     * Manages a subset of pages.
     */
    class BufferPoolShard {
    private:
        int fd_;
        size_t capacity_;

        std::unique_ptr<Frame[]> frames_;
        std::list<size_t> lru_list_;
        std::unordered_map<PageID, size_t> page_table_;
        std::unordered_map<size_t, std::list<size_t>::iterator> lru_map_;
        std::mutex mutex_;

        void* memory_block_;

    public:
        BufferPoolShard(int fd, size_t capacity) : fd_(fd), capacity_(capacity) {
            memory_block_ = memory::aligned_alloc(capacity_ * PAGE_SIZE, PAGE_SIZE);
            if (!memory_block_) throw std::runtime_error("Shard OOM");

            frames_ = std::make_unique<Frame[]>(capacity_);
            for (size_t i = 0; i < capacity_; ++i) {
                frames_[i].data = (uint8_t*)memory_block_ + (i * PAGE_SIZE);
                lru_list_.push_back(i);
                lru_map_[i] = --lru_list_.end();
            }
        }

        ~BufferPoolShard() {
            memory::aligned_free(memory_block_);
        }

        Frame& fetch(PageID page_id) {
            std::unique_lock<std::mutex> lock(mutex_);

            if (page_table_.count(page_id)) {
                size_t idx = page_table_[page_id];
                Frame& f = frames_[idx];
                f.pin_count++;

                lru_list_.erase(lru_map_[idx]);
                lru_list_.push_front(idx);
                lru_map_[idx] = lru_list_.begin();
                return f;
            }

            size_t victim_idx = evict();
            Frame& victim = frames_[victim_idx];

            page_table_.erase(victim.page_id);
            victim.page_id = page_id;
            victim.pin_count = 1;
            victim.dirty = false;
            page_table_[page_id] = victim_idx;

            lru_list_.erase(lru_map_[victim_idx]);
            lru_list_.push_front(victim_idx);
            lru_map_[victim_idx] = lru_list_.begin();

            read_page(page_id, victim.data);
            return victim;
        }

        void unpin(PageID page_id, bool dirty) {
            std::unique_lock<std::mutex> lock(mutex_);
            if (!page_table_.count(page_id)) return;

            size_t idx = page_table_[page_id];
            if (frames_[idx].pin_count > 0) frames_[idx].pin_count--;
            if (dirty) frames_[idx].dirty = true;
        }

        void flush() {
            std::unique_lock<std::mutex> lock(mutex_);
            for (size_t i = 0; i < capacity_; ++i) {
                if (frames_[i].dirty && frames_[i].page_id != INVALID_PAGE_ID) {
                    write_page(frames_[i].page_id, frames_[i].data);
                    frames_[i].dirty = false;
                }
            }
        }

        // Scan for fragmented pages (Simulated Vacuum Scanner)
        std::vector<PageID> scan_for_vacuum() {
             std::unique_lock<std::mutex> lock(mutex_);
             std::vector<PageID> candidates;
             for (size_t i = 0; i < capacity_; ++i) {
                 if (frames_[i].pin_count == 0 && frames_[i].page_id != INVALID_PAGE_ID) {
                     candidates.push_back(frames_[i].page_id);
                 }
             }
             return candidates;
        }

        Frame* peek_frame(PageID pid) {
             std::unique_lock<std::mutex> lock(mutex_);
             if (!page_table_.count(pid)) return nullptr;
             return &frames_[page_table_[pid]];
        }

    private:
        size_t evict() {
            for (auto it = lru_list_.rbegin(); it != lru_list_.rend(); ++it) {
                size_t idx = *it;
                if (frames_[idx].pin_count == 0) {
                    if (frames_[idx].dirty) {
                        write_page(frames_[idx].page_id, frames_[idx].data);
                    }
                    return idx;
                }
            }
            throw std::runtime_error("Shard Full: All Pages Pinned");
        }

        void read_page(PageID pid, void* buf) {
            ssize_t offset = (size_t)pid * PAGE_SIZE;
            if (pread(fd_, buf, PAGE_SIZE, offset) != PAGE_SIZE) {
                std::memset(buf, 0, PAGE_SIZE);
            }
        }

        void write_page(PageID pid, void* buf) {
            ssize_t offset = (size_t)pid * PAGE_SIZE;
            if (pwrite(fd_, buf, PAGE_SIZE, offset) != PAGE_SIZE) {
                // Log error
            }
        }
    };

    class PageManager {
    private:
        std::string filename_;
        int fd_;
        uint32_t total_pages_;
        std::atomic<uint32_t> next_page_id_;
        std::atomic<bool> vacuum_running_;
        std::thread vacuum_thread_;

        static const int SHARD_COUNT = 16;
        std::vector<std::unique_ptr<BufferPoolShard>> shards_;

    public:
        PageManager(const std::string& filename, size_t pool_size_pages = 1000)
            : filename_(filename), vacuum_running_(false) {

            int flags = O_RDWR | O_CREAT;
#ifdef __linux__
            flags |= O_DIRECT;
#endif
            fd_ = open(filename.c_str(), flags, 0644);
            if (fd_ < 0) throw std::runtime_error("Open Failed");

            struct stat st;
            fstat(fd_, &st);
            total_pages_ = st.st_size / PAGE_SIZE;
            next_page_id_ = total_pages_;

            size_t pages_per_shard = pool_size_pages / SHARD_COUNT;
            if (pages_per_shard < 10) pages_per_shard = 10;

            for(int i=0; i<SHARD_COUNT; ++i) {
                shards_.push_back(std::make_unique<BufferPoolShard>(fd_, pages_per_shard));
            }
        }

        ~PageManager() {
            stop_vacuum();
            flushAll();
            close(fd_);
        }

        Frame& fetchPage(PageID pid) {
            return shards_[pid % SHARD_COUNT]->fetch(pid);
        }

        void unpinPage(PageID pid, bool dirty) {
            shards_[pid % SHARD_COUNT]->unpin(pid, dirty);
        }

        PageID allocatePage() {
            return next_page_id_++;
        }

        std::vector<PageID> allocateSuperPage(int count) {
            std::vector<PageID> pages;
            uint32_t start = next_page_id_.fetch_add(count);
            for(int i=0; i<count; ++i) pages.push_back(start + i);
            return pages;
        }

        void flushAll() {
            for(auto& s : shards_) s->flush();
        }

        uint32_t totalPages() const { return next_page_id_; }

        void start_vacuum() {
            if (vacuum_running_) return;
            vacuum_running_ = true;
            vacuum_thread_ = std::thread([this]() {
                while(vacuum_running_) {
                    std::this_thread::sleep_for(std::chrono::milliseconds(200));
                    for(auto& s : shards_) {
                        auto candidates = s->scan_for_vacuum();
                        for(PageID pid : candidates) {
                            if (!vacuum_running_) break;
                            Frame& frame = fetchPage(pid);
                            // Simulate compaction work (touch memory)
                            volatile uint8_t* ptr = (volatile uint8_t*)frame.data;
                            if (ptr[0] == 0) ptr[0] = 0;
                            unpinPage(pid, false);
                        }
                    }
                }
            });
        }

        void stop_vacuum() {
            vacuum_running_ = false;
            if(vacuum_thread_.joinable()) vacuum_thread_.join();
        }
    };

} // namespace storage
} // namespace aion

#endif // ALETHEIA_PAGE_MANAGER_H
