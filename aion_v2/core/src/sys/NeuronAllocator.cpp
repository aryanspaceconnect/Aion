#include <sys/mman.h>
#include <vector>
#include <list>
#include <iostream>
#include <cstdint>
#include <cstring>
#include <mutex>
#include <unistd.h>
#include <stack>

namespace Aion {
namespace Sys {

struct NeuronBlock {
    void* ptr;
    size_t size;
    bool is_huge;
};

class NeuronAllocator {
private:
    const size_t CACHE_LINE_SIZE = 64;
    const size_t HUGE_PAGE_SIZE = 2 * 1024 * 1024;

    std::mutex allocator_mutex;
    std::vector<NeuronBlock> allocations;

    // FREE LIST for recycling 4KB pages (Fixes Vuln 2: Memory Leak)
    std::stack<void*> free_list_4k;

public:
    NeuronAllocator() = default;

    void* allocate(size_t size) {
        std::lock_guard<std::mutex> lock(allocator_mutex);

        // 1. Check Free List for standard pages
        if (size == 4096 && !free_list_4k.empty()) {
            void* ptr = free_list_4k.top();
            free_list_4k.pop();
            std::memset(ptr, 0, size); // Sanitize
            return ptr;
        }

        // 2. Huge Page Allocation
        if (size >= HUGE_PAGE_SIZE) {
            void* ptr = mmap(nullptr, size, PROT_READ | PROT_WRITE,
                             MAP_PRIVATE | MAP_ANONYMOUS | MAP_HUGETLB, -1, 0);
            if (ptr != MAP_FAILED) {
                allocations.push_back({ptr, size, true});
                return ptr;
            }
        }

        // 3. Standard Allocation
        void* ptr = nullptr;
        if (posix_memalign(&ptr, CACHE_LINE_SIZE, size) != 0) {
            return nullptr;
        }

        std::memset(ptr, 0, size);
        allocations.push_back({ptr, size, false});
        return ptr;
    }

    void deallocate(void* ptr) {
        std::lock_guard<std::mutex> lock(allocator_mutex);

        // RECYCLING LOGIC
        // We only recycle 4KB pages for now as they are the most common unit
        // Finding the block metadata is slow O(N), so we optimization:
        // In a real allocator, the metadata is stored in the page header.
        // Here, we scan.

        auto it = allocations.begin();
        while(it != allocations.end()) {
            if (it->ptr == ptr) {
                if (it->size == 4096 && !it->is_huge) {
                    // Recycle
                    free_list_4k.push(ptr);
                    // Don't remove from allocations vector yet to keep ownership track
                    // Actually, to simulate "Free", we should just keep it in the pool
                    // Ideally we remove from 'allocations' tracking and move to free list.
                    // But 'allocations' is for destructor cleanup.
                    // Let's just return early.
                    return;
                }

                // If not recyclable (huge or weird size), free it OS
                if (it->is_huge) {
                    munmap(ptr, it->size);
                } else {
                    free(ptr);
                }
                allocations.erase(it);
                return;
            }
            ++it;
        }
    }

    void status() {
        std::lock_guard<std::mutex> lock(allocator_mutex);
        size_t total = 0;
        for (const auto& b : allocations) total += b.size;
        std::cout << "[NeuronAllocator] Active: " << (total/1024) << "KB | Recyclable Pages: " << free_list_4k.size() << std::endl;
    }
};

} // namespace Sys
} // namespace Aion
