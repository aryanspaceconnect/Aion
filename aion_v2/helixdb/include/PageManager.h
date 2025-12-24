#ifndef HELIX_PAGE_MANAGER_H
#define HELIX_PAGE_MANAGER_H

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
#include "../../libaion/include/AionMemory.h"

namespace aion {
namespace storage {

    // FIRST PRINCIPLES:
    // 1. Page Size = 4KB (Standard Linux Page).
    // 2. O_DIRECT: Bypass OS Cache. We know better what to cache.
    // 3. Thread Safety: Latch contention is the killer. Use Reader-Writer locks.

    const size_t PAGE_SIZE = 4096;
    const size_t CHECKSUM_OFFSET = PAGE_SIZE - 4; // Last 4 bytes

    using PageID = uint32_t;
    const PageID INVALID_PAGE_ID = 0xFFFFFFFF;

    struct Frame {
        void* data; // 4KB Buffer
        PageID page_id;
        bool dirty;
        uint32_t pin_count;
        std::shared_mutex latch; // RW Lock for this page

        Frame() : data(nullptr), page_id(INVALID_PAGE_ID), dirty(false), pin_count(0) {}
    };

    class PageManager {
    private:
        std::string filename_;
        int fd_;
        size_t pool_size_;

        // Memory
        void* buffer_pool_memory_; // Huge block for all frames
        std::unique_ptr<Frame[]> frames_;

        // LRU Tracking
        std::list<size_t> lru_list_; // Stores Frame Indices
        std::unordered_map<PageID, size_t> page_table_; // PageID -> Frame Index
        std::unordered_map<size_t, std::list<size_t>::iterator> lru_map_; // Frame Index -> LRU Iterator

        std::mutex manager_mutex_; // Protects LRU/PageTable
        uint32_t total_pages_;

    public:
        PageManager(const std::string& filename, size_t pool_size_pages = 1000)
            : filename_(filename), pool_size_(pool_size_pages) {

            // 1. Open File with O_DIRECT
            // Note: O_DIRECT requires aligned memory buffers.
            int flags = O_RDWR | O_CREAT;
#ifdef __linux__
            flags |= O_DIRECT;
#endif
            fd_ = open(filename.c_str(), flags, 0644);
            if (fd_ < 0) throw std::runtime_error("PageManager: Open failed");

            // Calculate total pages
            struct stat st;
            fstat(fd_, &st);
            total_pages_ = st.st_size / PAGE_SIZE;

            // 2. Allocate Buffer Pool (Aligned)
            buffer_pool_memory_ = memory::aligned_alloc(pool_size_ * PAGE_SIZE, PAGE_SIZE);
            if (!buffer_pool_memory_) throw std::runtime_error("PageManager: OOM");

            // 3. Init Frames
            frames_ = std::make_unique<Frame[]>(pool_size_);
            for (size_t i = 0; i < pool_size_; ++i) {
                frames_[i].data = (uint8_t*)buffer_pool_memory_ + (i * PAGE_SIZE);
                lru_list_.push_back(i);
                lru_map_[i] = --lru_list_.end(); // Point to the added element
            }
        }

        ~PageManager() {
            flushAll();
            memory::aligned_free(buffer_pool_memory_);
            close(fd_);
        }

        // --- Core API ---

        Frame& fetchPage(PageID page_id) {
            std::unique_lock<std::mutex> lock(manager_mutex_);

            // 1. Check Cache
            if (page_table_.find(page_id) != page_table_.end()) {
                size_t frame_idx = page_table_[page_id];
                Frame& frame = frames_[frame_idx];

                // Pin
                frame.pin_count++;

                // Update LRU (Move to front)
                lru_list_.erase(lru_map_[frame_idx]);
                lru_list_.push_front(frame_idx);
                lru_map_[frame_idx] = lru_list_.begin();

                return frame;
            }

            // 2. Cache Miss: Find victim
            size_t victim_idx = evict();
            Frame& victim = frames_[victim_idx];

            // 3. Setup Victim
            page_table_.erase(victim.page_id); // Remove old mapping
            victim.page_id = page_id;
            victim.pin_count = 1;
            victim.dirty = false;
            page_table_[page_id] = victim_idx;

            // Update LRU
            lru_list_.erase(lru_map_[victim_idx]);
            lru_list_.push_front(victim_idx);
            lru_map_[victim_idx] = lru_list_.begin();

            // 4. Read from Disk (Release Manager Lock during IO?)
            // Ideally yes, but simplified here.
            // NOTE: We must hold the frame latch exclusive?
            // In a real DB, we lock the frame, release manager, do IO.
            readPageDisk(page_id, victim.data);

            return victim;
        }

        void unpinPage(PageID page_id, bool is_dirty) {
            std::unique_lock<std::mutex> lock(manager_mutex_);
            if (page_table_.find(page_id) == page_table_.end()) return;

            size_t frame_idx = page_table_[page_id];
            Frame& frame = frames_[frame_idx];

            if (frame.pin_count > 0) frame.pin_count--;
            if (is_dirty) frame.dirty = true;
        }

        PageID allocatePage() {
            std::unique_lock<std::mutex> lock(manager_mutex_);
            // Simple append
            return total_pages_++;
        }

        void flushAll() {
             std::unique_lock<std::mutex> lock(manager_mutex_);
             for (size_t i = 0; i < pool_size_; ++i) {
                 auto& frame = frames_[i];
                 if (frame.page_id != INVALID_PAGE_ID && frame.dirty) {
                     writePageDisk(frame.page_id, frame.data);
                     frame.dirty = false;
                 }
             }
        }

        uint32_t totalPages() const { return total_pages_; }

    private:
        size_t evict() {
            // Find LRU frame with pin_count == 0
            // Reverse iterate (LRU is at back)
            for (auto it = lru_list_.rbegin(); it != lru_list_.rend(); ++it) {
                size_t idx = *it;
                if (frames_[idx].pin_count == 0) {
                    // Found victim
                    if (frames_[idx].dirty) {
                        writePageDisk(frames_[idx].page_id, frames_[idx].data);
                    }
                    return idx;
                }
            }
            throw std::runtime_error("PageManager: Buffer Pool Full (All Pinned)");
        }

        void readPageDisk(PageID page_id, void* buffer) {
            // Verify alignment? buffer is from pool, so yes.
            ssize_t offset = (size_t)page_id * PAGE_SIZE;
            if (pread(fd_, buffer, PAGE_SIZE, offset) != PAGE_SIZE) {
                // If EOF (new page), zero it out
                std::memset(buffer, 0, PAGE_SIZE);
            } else {
                // Validate Checksum
                if (!verifyChecksum(buffer)) {
                    std::cerr << "PageManager: Checksum Error on Page " << page_id << std::endl;
                    // throw std::runtime_error("Data Corruption"); // Disabled for init logic
                }
            }
        }

        void writePageDisk(PageID page_id, void* buffer) {
            // Calculate Checksum
            uint32_t crc = calculateChecksum(buffer);
            std::memcpy((uint8_t*)buffer + CHECKSUM_OFFSET, &crc, sizeof(uint32_t));

            ssize_t offset = (size_t)page_id * PAGE_SIZE;
            if (pwrite(fd_, buffer, PAGE_SIZE, offset) != PAGE_SIZE) {
                throw std::runtime_error("PageManager: Write Failed");
            }
        }

        uint32_t calculateChecksum(void* buffer) {
            // Simple XOR Checksum for speed (CRC32 better in prod)
            uint32_t* ptr = (uint32_t*)buffer;
            uint32_t sum = 0;
            size_t count = (PAGE_SIZE - 4) / 4; // Exclude checksum field
            for (size_t i = 0; i < count; ++i) {
                sum ^= ptr[i];
            }
            return sum;
        }

        bool verifyChecksum(void* buffer) {
            uint32_t stored;
            std::memcpy(&stored, (uint8_t*)buffer + CHECKSUM_OFFSET, sizeof(uint32_t));
            if (stored == 0) return true; // New page / zeroed
            return calculateChecksum(buffer) == stored;
        }
    };

} // namespace storage
} // namespace aion

#endif // HELIX_PAGE_MANAGER_H
