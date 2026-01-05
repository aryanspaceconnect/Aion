#include <sys/mman.h>
#include <vector>
#include <list>
#include <iostream>
#include <cstdint>
#include <cstring>
#include <mutex>
#include <unistd.h>

namespace Aion {
namespace Sys {

// Structure to track a block of memory
struct NeuronBlock {
    void* ptr;
    size_t size;
    bool is_huge;
};

class NeuronAllocator {
private:
    const size_t CACHE_LINE_SIZE = 64;
    // 2MB Huge Page Size (x86 standard)
    const size_t HUGE_PAGE_SIZE = 2 * 1024 * 1024;

    std::mutex allocator_mutex;
    std::vector<NeuronBlock> allocations;

public:
    NeuronAllocator() = default;

    // Allocate memory aligned to cache line
    void* allocate(size_t size) {
        std::lock_guard<std::mutex> lock(allocator_mutex);

        // If size is large, try Huge Pages
        if (size >= HUGE_PAGE_SIZE) {
            void* ptr = mmap(nullptr, size, PROT_READ | PROT_WRITE,
                             MAP_PRIVATE | MAP_ANONYMOUS | MAP_HUGETLB, -1, 0);
            if (ptr != MAP_FAILED) {
                allocations.push_back({ptr, size, true});
                return ptr;
            }
            // Fallback to standard allocation if huge pages fail (often disabled in containers)
        }

        // Standard aligned allocation
        void* ptr = nullptr;
        if (posix_memalign(&ptr, CACHE_LINE_SIZE, size) != 0) {
            return nullptr;
        }

        // Zero out memory (Biological "Blank Slate")
        std::memset(ptr, 0, size);

        allocations.push_back({ptr, size, false});
        return ptr;
    }

    void deallocate(void* ptr) {
        std::lock_guard<std::mutex> lock(allocator_mutex);
        for (auto it = allocations.begin(); it != allocations.end(); ++it) {
            if (it->ptr == ptr) {
                if (it->is_huge) {
                    munmap(ptr, it->size);
                } else {
                    free(ptr);
                }
                allocations.erase(it);
                return;
            }
        }
    }

    // Reports memory usage stats
    void status() {
        size_t total = 0;
        size_t huge = 0;
        for (const auto& b : allocations) {
            total += b.size;
            if (b.is_huge) huge += b.size;
        }
        std::cout << "[NeuronAllocator] Total: " << total / 1024 << "KB | HugePages: " << huge / 1024 << "KB" << std::endl;
    }
};

} // namespace Sys
} // namespace Aion
