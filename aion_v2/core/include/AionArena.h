#ifndef AION_ARENA_H
#define AION_ARENA_H

#include <cstddef>
#include <cstdint>
#include <cstdlib>
#include <vector>
#include <stdexcept>
#include <cstring>

namespace aion {
namespace memory {

    /**
     * @brief AionArena: A Linear Memory Allocator.
     *
     * First Principles:
     * Malloc is slow because it searches for free blocks.
     * We just move a pointer forward. Allocation is O(1).
     * Deallocation is O(1) (reset the pointer).
     */
    class Arena {
    private:
        uint8_t* memory_block;
        size_t size;
        size_t offset;

    public:
        Arena(size_t block_size) : size(block_size), offset(0) {
            memory_block = (uint8_t*)std::malloc(size);
            if (!memory_block) {
                throw std::runtime_error("AionArena: Out of memory");
            }
        }

        ~Arena() {
            std::free(memory_block);
        }

        template<typename T>
        T* alloc(size_t count = 1) {
            size_t bytes_needed = sizeof(T) * count;

            // Alignment (8 byte align)
            size_t current_addr = (size_t)(memory_block + offset);
            size_t padding = (8 - (current_addr % 8)) % 8;

            if (offset + padding + bytes_needed > size) {
                throw std::runtime_error("AionArena: Arena full");
            }

            offset += padding;
            T* ptr = (T*)(memory_block + offset);
            offset += bytes_needed;

            return ptr;
        }

        void reset() {
            offset = 0;
        }

        size_t used() const { return offset; }
    };

}
}

#endif
