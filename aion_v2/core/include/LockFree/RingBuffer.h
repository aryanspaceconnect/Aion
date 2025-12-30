#ifndef AION_LOCKFREE_RINGBUFFER_H
#define AION_LOCKFREE_RINGBUFFER_H

#include <atomic>
#include <vector>
#include <optional>
#include <thread>

namespace aion {
namespace lockfree {

    /**
     * @brief SPSC (Single Producer Single Consumer) Wait-Free Ring Buffer.
     *
     * FIRST PRINCIPLES:
     * 1. No Locks: Use std::atomic memory_order_acquire/release.
     * 2. Cache Padding: Prevent False Sharing between head and tail (cache line 64 bytes).
     * 3. Masking: Size must be Power of 2 to use bitwise AND instead of modulo.
     */

    template <typename T>
    class RingBuffer {
    private:
        struct Node {
            T data;
        };

        static const size_t CACHE_LINE = 64;

        // Align to cache line to prevent false sharing
        alignas(CACHE_LINE) std::atomic<size_t> head_; // Producer writes
        alignas(CACHE_LINE) std::atomic<size_t> tail_; // Consumer reads

        size_t capacity_;
        size_t mask_;
        Node* buffer_;

    public:
        explicit RingBuffer(size_t capacity) {
            // Round up to power of 2
            size_t pow2 = 1;
            while (pow2 < capacity) pow2 <<= 1;

            capacity_ = pow2;
            mask_ = capacity_ - 1;
            buffer_ = new Node[capacity_];

            head_.store(0, std::memory_order_relaxed);
            tail_.store(0, std::memory_order_relaxed);
        }

        ~RingBuffer() {
            delete[] buffer_;
        }

        /**
         * @brief Enqueue item.
         * @return true if successful, false if full.
         * Wait-Free.
         */
        bool push(const T& item) {
            size_t h = head_.load(std::memory_order_relaxed);
            size_t next_h = (h + 1) & mask_;

            if (next_h == tail_.load(std::memory_order_acquire)) {
                return false; // Full
            }

            buffer_[h].data = item;
            head_.store(next_h, std::memory_order_release);
            return true;
        }

        /**
         * @brief Dequeue item.
         * @return true if item popped, false if empty.
         * Wait-Free.
         */
        bool pop(T& item) {
            size_t t = tail_.load(std::memory_order_relaxed);

            if (t == head_.load(std::memory_order_acquire)) {
                return false; // Empty
            }

            item = buffer_[t].data;
            tail_.store((t + 1) & mask_, std::memory_order_release);
            return true;
        }
    };

    /**
     * @brief MPMC (Multi-Producer Multi-Consumer) Lock-Free Queue.
     * Uses Turnstile / Ticket pattern or CAS.
     * Implementation simplified for Builder Mode (std::atomic CAS loop).
     */
    template <typename T>
    class MpmcQueue {
    private:
        struct Node {
            T data;
            std::atomic<size_t> seq;
        };

        static const size_t CACHE_LINE = 64;

        alignas(CACHE_LINE) std::atomic<size_t> head_;
        alignas(CACHE_LINE) std::atomic<size_t> tail_;

        size_t capacity_;
        size_t mask_;
        Node* buffer_;

    public:
        MpmcQueue(size_t capacity) {
            size_t pow2 = 1;
            while (pow2 < capacity) pow2 <<= 1;
            capacity_ = pow2;
            mask_ = capacity_ - 1;
            buffer_ = new Node[capacity_];

            for (size_t i = 0; i < capacity_; ++i) {
                buffer_[i].seq.store(i, std::memory_order_relaxed);
            }
            head_.store(0, std::memory_order_relaxed);
            tail_.store(0, std::memory_order_relaxed);
        }

        ~MpmcQueue() { delete[] buffer_; }

        bool push(const T& data) {
            size_t pos = head_.load(std::memory_order_relaxed);
            while (true) {
                Node& node = buffer_[pos & mask_];
                size_t seq = node.seq.load(std::memory_order_acquire);
                intptr_t dif = (intptr_t)seq - (intptr_t)pos;

                if (dif == 0) {
                    if (head_.compare_exchange_weak(pos, pos + 1, std::memory_order_relaxed)) {
                        node.data = data;
                        node.seq.store(pos + 1, std::memory_order_release);
                        return true;
                    }
                } else if (dif < 0) {
                    return false; // Full
                } else {
                    pos = head_.load(std::memory_order_relaxed);
                    std::this_thread::yield();
                }
            }
        }

        bool pop(T& data) {
            size_t pos = tail_.load(std::memory_order_relaxed);
            while (true) {
                Node& node = buffer_[pos & mask_];
                size_t seq = node.seq.load(std::memory_order_acquire);
                intptr_t dif = (intptr_t)seq - (intptr_t)(pos + 1);

                if (dif == 0) {
                    if (tail_.compare_exchange_weak(pos, pos + 1, std::memory_order_relaxed)) {
                        data = node.data;
                        node.seq.store(pos + mask_ + 1, std::memory_order_release);
                        return true;
                    }
                } else if (dif < 0) {
                    return false; // Empty
                } else {
                    pos = tail_.load(std::memory_order_relaxed);
                    std::this_thread::yield();
                }
            }
        }
    };

}
}

#endif // AION_LOCKFREE_RINGBUFFER_H
