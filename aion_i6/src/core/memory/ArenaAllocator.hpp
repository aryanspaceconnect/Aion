#pragma once

#include <cstdint>
#include <vector>
#include <atomic>
#include <mutex>
#include <thread>
#include <sys/mman.h>
#include <iostream>
#include <cstring>

namespace Aion {
namespace I6 {
namespace Memory {

/**
 * @brief ArenaAllocator
 * Industrial Grade Memory Management.
 *
 * 1. HugePage Support: Allocates 2MB blocks to reduce TLB misses.
 * 2. Thread-Local Caches: Lock-free allocation for common path.
 * 3. Bump Pointer: Extremely fast sub-allocation.
 */
class ArenaAllocator {
    static const size_t HUGE_PAGE_SIZE = 2 * 1024 * 1024; // 2MB

    struct Block {
        uint8_t* ptr;
        size_t size;
        Block* next;
    };

    struct ThreadCache {
        uint8_t* current_block;
        size_t offset;
        size_t remaining;
    };

    // Global list of huge pages (Fallback)
    Block* global_head = nullptr;
    std::mutex global_mutex;

    // Thread Local Storage
    static thread_local ThreadCache tcache;

public:
    void* allocate(size_t size) {
        // Alignment (8 bytes)
        size = (size + 7) & ~7;

        // If huge, bypass (Robustness)
        if (size > HUGE_PAGE_SIZE / 2) {
            void* ptr = mmap(nullptr, size, PROT_READ | PROT_WRITE, MAP_PRIVATE | MAP_ANONYMOUS, -1, 0);
            return ptr; // Leaked in this simple implementation, need tracker
        }

        // 1. Try Thread Cache (Bump Pointer)
        if (tcache.current_block && tcache.remaining >= size) {
            void* ptr = tcache.current_block + tcache.offset;
            tcache.offset += size;
            tcache.remaining -= size;
            return ptr;
        }

        // 2. Refill TCache from Global (Locking)
        refill_tcache();

        // 3. Retry
        if (tcache.current_block && tcache.remaining >= size) {
            void* ptr = tcache.current_block + tcache.offset;
            tcache.offset += size;
            tcache.remaining -= size;
            return ptr;
        }

        return nullptr; // OOM
    }

private:
    void refill_tcache() {
        std::lock_guard<std::mutex> lock(global_mutex);

        // Allocate new Huge Page
        void* ptr = mmap(nullptr, HUGE_PAGE_SIZE, PROT_READ | PROT_WRITE, MAP_PRIVATE | MAP_ANONYMOUS | MAP_HUGETLB, -1, 0);
        if (ptr == MAP_FAILED) {
            // Fallback to normal pages if HugePages not enabled/available
            ptr = mmap(nullptr, HUGE_PAGE_SIZE, PROT_READ | PROT_WRITE, MAP_PRIVATE | MAP_ANONYMOUS, -1, 0);
        }

        if (ptr != MAP_FAILED) {
            Block* b = new Block{(uint8_t*)ptr, HUGE_PAGE_SIZE, global_head};
            global_head = b;

            tcache.current_block = (uint8_t*)ptr;
            tcache.offset = 0;
            tcache.remaining = HUGE_PAGE_SIZE;
        }
    }
};

thread_local ArenaAllocator::ThreadCache ArenaAllocator::tcache = {nullptr, 0, 0};

}
}
}
