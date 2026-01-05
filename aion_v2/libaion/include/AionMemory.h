#ifndef AION_MEMORY_H
#define AION_MEMORY_H

#include <cstddef>
#include <cstdint>
#include <cstdlib>
#include <vector>
#include <memory>
#include <mutex>
#include <stdexcept>
#include <type_traits>
#include <functional>

namespace aion {
namespace memory {

    /**
     * @brief Aligned Memory Allocator.
     * Ensures pointers are aligned to cache lines (64 bytes) or pages (4096 bytes).
     */
    inline void* aligned_alloc(size_t size, size_t alignment) {
        // C++17 aligned_alloc or posix_memalign
        void* ptr = nullptr;
#ifdef _MSC_VER
        ptr = _aligned_malloc(size, alignment);
#else
        if (posix_memalign(&ptr, alignment, size) != 0) {
            return nullptr;
        }
#endif
        return ptr;
    }

    inline void aligned_free(void* ptr) {
#ifdef _MSC_VER
        _aligned_free(ptr);
#else
        std::free(ptr);
#endif
    }

    /**
     * @brief Linear Arena Allocator.
     * Use Case: Request-scoped memory.
     * Strategy: Allocate a huge block upfront. Bump a pointer.
     * Speed: ~2 CPU cycles per alloc.
     */
    class Arena {
    private:
        struct Block {
            uint8_t* data;
            size_t size;
            size_t used;
            Block* next;
        };

        Block* head_;
        size_t block_size_;
        std::vector<std::function<void()>> destructors_;

    public:
        explicit Arena(size_t block_size = 1024 * 1024) // 1MB default
            : block_size_(block_size) {
            head_ = create_block(block_size_);
        }

        ~Arena() {
            reset();
            // Free all blocks
            Block* curr = head_;
            while (curr) {
                Block* next = curr->next;
                std::free(curr->data);
                delete curr;
                curr = next;
            }
        }

        // Disable Copy
        Arena(const Arena&) = delete;
        Arena& operator=(const Arena&) = delete;

        template<typename T, typename... Args>
        T* alloc(Args&&... args) {
            // Calculate alignment
            size_t align = alignof(T);
            size_t size = sizeof(T);

            // Align current pointer
            void* ptr = align_forward(head_->data + head_->used, align);
            size_t padding = (uint8_t*)ptr - (head_->data + head_->used);
            size_t total_needed = padding + size;

            if (head_->used + total_needed > head_->size) {
                // Allocation doesn't fit in current block.
                // If it's huge, handle separately? For now, just alloc new block.
                size_t new_size = std::max(block_size_, total_needed);
                Block* new_block = create_block(new_size);
                new_block->next = head_;
                head_ = new_block;

                ptr = head_->data; // Aligned by default (malloc align)
                // Re-align strict if T requires > 8/16 bytes
                ptr = align_forward(ptr, align);
                padding = (uint8_t*)ptr - head_->data;
                total_needed = padding + size;
            }

            // Commit
            head_->used += total_needed;
            T* obj = new (ptr) T(std::forward<Args>(args)...);

            // Register destructor if non-trivial
            if constexpr (!std::is_trivially_destructible_v<T>) {
                destructors_.push_back([obj]() { obj->~T(); });
            }

            return obj;
        }

        template<typename T>
        T* alloc_array(size_t count) {
            size_t align = alignof(T);
            size_t size = sizeof(T) * count;

             // Align current pointer
            void* ptr = align_forward(head_->data + head_->used, align);
            size_t padding = (uint8_t*)ptr - (head_->data + head_->used);
            size_t total_needed = padding + size;

            if (head_->used + total_needed > head_->size) {
                size_t new_size = std::max(block_size_, total_needed);
                Block* new_block = create_block(new_size);
                new_block->next = head_;
                head_ = new_block;
                 ptr = align_forward(head_->data, align);
                 padding = (uint8_t*)ptr - head_->data;
                 total_needed = padding + size;
            }

            head_->used += total_needed;
            T* obj_array = (T*)ptr;

            // Default construct
            for(size_t i=0; i<count; ++i) {
                new (obj_array + i) T();
            }

            if constexpr (!std::is_trivially_destructible_v<T>) {
                 destructors_.push_back([obj_array, count]() {
                     for(size_t i=0; i<count; ++i) obj_array[i].~T();
                 });
            }

            return obj_array;
        }

        void reset() {
            // Run destructors in reverse order
            for (auto it = destructors_.rbegin(); it != destructors_.rend(); ++it) {
                (*it)();
            }
            destructors_.clear();

            // Reset blocks (keep memory, reset cursors)
            Block* curr = head_;
            while (curr) {
                curr->used = 0;
                curr = curr->next;
            }
        }

    private:
        Block* create_block(size_t size) {
            Block* b = new Block;
            b->data = (uint8_t*)std::malloc(size);
            if (!b->data) throw std::runtime_error("Arena: OOM");
            b->size = size;
            b->used = 0;
            b->next = nullptr;
            return b;
        }

        void* align_forward(void* ptr, size_t alignment) {
            uintptr_t uptr = (uintptr_t)ptr;
            uintptr_t aligned = (uptr + (alignment - 1)) & ~(alignment - 1);
            return (void*)aligned;
        }
    };

    /**
     * @brief Pool Allocator.
     * Use Case: Frequent alloc/free of fixed-size objects (Nodes).
     * Strategy: Free List. O(1) alloc/free.
     */
    template <typename T>
    class Pool {
    private:
        struct Chunk {
            Chunk* next;
        };

        Chunk* free_list_;
        std::vector<void*> blocks_; // To free at end
        size_t block_size_count_;
        std::mutex mutex_; // Thread-safe?

    public:
        Pool(size_t block_size_count = 1024)
            : free_list_(nullptr), block_size_count_(block_size_count) {}

        ~Pool() {
            for (void* block : blocks_) {
                std::free(block);
            }
        }

        template<typename... Args>
        T* alloc(Args&&... args) {
            // std::lock_guard<std::mutex> lock(mutex_); // Single thread for now

            if (!free_list_) {
                expand();
            }

            Chunk* chunk = free_list_;
            free_list_ = chunk->next;

            return new (chunk) T(std::forward<Args>(args)...);
        }

        void free(T* ptr) {
            if (!ptr) return;

            // Destruct
            ptr->~T();

            // Add to free list
            Chunk* chunk = reinterpret_cast<Chunk*>(ptr);
            chunk->next = free_list_;
            free_list_ = chunk;
        }

    private:
        void expand() {
            size_t size = std::max(sizeof(T), sizeof(Chunk));
            size_t block_bytes = size * block_size_count_;

            uint8_t* block = (uint8_t*)std::malloc(block_bytes);
            if (!block) throw std::runtime_error("Pool: OOM");
            blocks_.push_back(block);

            // Link chunks
            for (size_t i = 0; i < block_size_count_ - 1; ++i) {
                Chunk* curr = reinterpret_cast<Chunk*>(block + i * size);
                Chunk* next = reinterpret_cast<Chunk*>(block + (i + 1) * size);
                curr->next = next;
            }

            Chunk* last = reinterpret_cast<Chunk*>(block + (block_size_count_ - 1) * size);
            last->next = nullptr;

            free_list_ = reinterpret_cast<Chunk*>(block);
        }
    };

} // namespace memory
} // namespace aion

#endif // AION_MEMORY_H
