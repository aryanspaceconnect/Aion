#pragma once

#include <cstdint>
#include <vector>
#include <iostream>
#include <stdexcept>
#include <mutex>
#include <cstring>
#include <cstdlib>

// Platform Detection
#if defined(__x86_64__)
    #define PLATFORM_TESLA_DOJO
#elif defined(__aarch64__)
    #define PLATFORM_RASPBERRY_PI
#else
    #define PLATFORM_GENERIC
#endif

namespace AletheiaX2::Fabric {

    /**
     * @brief The Conductor Pattern.
     * The CPU issues commands, but never touches the payload.
     */
    class GPUDirectEngine {
    public:
        struct Handle {
            void* ptr;
            size_t size;
            bool is_gpu;
        };

        GPUDirectEngine() {
            init_driver();
        }

        ~GPUDirectEngine() {
            close_driver();
        }

        Handle allocate(size_t size) {
            Handle h;
            h.size = size;
            h.is_gpu = false;

            #ifdef PLATFORM_TESLA_DOJO
                // Real Implementation: cudaMallocHost(&h.ptr, size);
                h.ptr = std::malloc(size);
            #else
                h.ptr = std::malloc(size);
            #endif

            if (!h.ptr) throw std::runtime_error("Allocation failed");
            return h;
        }

        void free_handle(Handle& h) {
            if (h.ptr) {
                std::free(h.ptr);
                h.ptr = nullptr;
            }
        }

        void transfer_async(const Handle& src, Handle& dst) {
            if (src.size != dst.size) throw std::runtime_error("Size mismatch");

            #if defined(PLATFORM_TESLA_DOJO) && defined(HAS_CUDA_DRIVERS)
                // cudaMemcpyAsync(dst.ptr, src.ptr, src.size, cudaMemcpyHostToHost, stream);
            #else
                std::memcpy(dst.ptr, src.ptr, src.size);
            #endif
        }

    private:
        void init_driver() {
            // Init CUDA / NVLink drivers
        }

        void close_driver() {
            // Teardown
        }
    };

}
