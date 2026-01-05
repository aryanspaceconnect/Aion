#include <atomic>
#include "../include/AionMemory.h"
#include <iostream>

namespace aion {
namespace memory {

    // Implementation of non-template functions
    // (Currently mostly templates in header, but this file is reserved for the heavy lifting
    // when we move the Arena logic out of the header to reduce bloat).

    // For the repository builder, I will add a Memory Stats Tracker here.

    struct MemoryStats {
        std::atomic<size_t> allocated_bytes{0};
        std::atomic<size_t> freed_bytes{0};
        std::atomic<size_t> active_arenas{0};
    };

    static MemoryStats global_stats;

    void track_alloc(size_t bytes) {
        global_stats.allocated_bytes += bytes;
    }

    void track_free(size_t bytes) {
        global_stats.freed_bytes += bytes;
    }

    size_t get_active_memory() {
        return global_stats.allocated_bytes - global_stats.freed_bytes;
    }

} // namespace memory
} // namespace aion
