#ifndef AION_MEMORY_H
#define AION_MEMORY_H
#include <cstdlib>
namespace aion { namespace memory {
    inline void* aligned_alloc(size_t size, size_t align) { return std::aligned_alloc(align, size); }
    inline void aligned_free(void* ptr) { std::free(ptr); }
}}
#endif
