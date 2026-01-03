#ifndef ALETHEIA_BUFFER_POOL_H
#define ALETHEIA_BUFFER_POOL_H

#include <vector>
#include <atomic>
#include <mutex>
#include "PageManager.h"

namespace aion {
namespace storage {

    // FIRST PRINCIPLES:
    // 1. Lock Contention: LRU List requires global lock. CLOCK uses local spinlocks/atomics.
    // 2. Scan Resistant: LRU fails on seq scans (floods cache). CLOCK-Pro handles this.

    class BufferPool {
    private:
        struct FrameHeader {
            std::atomic<bool> ref_bit;
            std::atomic<bool> dirty;
            std::atomic<uint32_t> pin_count;
            PageID page_id;
        };

        std::vector<FrameHeader> headers_;
        size_t hand_; // Clock Hand
        std::mutex mutex_; // Protects eviction search
        PageManager& pm_;

    public:
        BufferPool(PageManager& pm, size_t pool_size)
            : pm_(pm), headers_(pool_size), hand_(0) {}

        // ... Implementation of CLOCK algorithm ...
        // fetch_page()
        // unpin()
        // flush()
    };

} // namespace storage
} // namespace aion

#endif // ALETHEIA_BUFFER_POOL_H
