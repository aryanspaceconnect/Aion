#include <cmath>
#include <vector>
#include <immintrin.h> // AVX2
#include <iostream>
#include <algorithm>

namespace aion {
namespace math {

    /**
     * @brief AionMath: High-Performance Vector Mathematics.
     *
     * FIRST PRINCIPLES:
     * 1. SIMD (Single Instruction Multiple Data): Process 8 floats (AVX) or 16 floats (AVX512) per cycle.
     * 2. Memory Alignment: Data must be aligned to 32/64 bytes for SIMD load/store.
     * 3. Loop Unrolling: Reduce branch prediction overhead.
     */

    // Align to 32 bytes for AVX2
    struct alignas(32) VectorBuffer {
        float* data;
        size_t size;

        VectorBuffer(size_t s) : size(s) {
            data = (float*)_mm_malloc(size * sizeof(float), 32);
        }

        ~VectorBuffer() {
            _mm_free(data);
        }
    };

    /**
     * @brief Computes Dot Product of two vectors using AVX2.
     * Logic: Load 8 floats, Multiply, Accumulate.
     */
    float dot_product_avx2(const float* a, const float* b, size_t size) {
        if (size % 8 != 0) {
            // Handle tail or fallback to scalar for small/unaligned
            float sum = 0.0f;
            for(size_t i=0; i<size; ++i) sum += a[i] * b[i];
            return sum;
        }

        __m256 sum = _mm256_setzero_ps();

        size_t i = 0;
        // Unroll 4x (32 floats per iter)
        for (; i + 32 <= size; i += 32) {
            __m256 a0 = _mm256_load_ps(a + i);
            __m256 b0 = _mm256_load_ps(b + i);
            __m256 mul0 = _mm256_mul_ps(a0, b0);
            sum = _mm256_add_ps(sum, mul0);

            __m256 a1 = _mm256_load_ps(a + i + 8);
            __m256 b1 = _mm256_load_ps(b + i + 8);
            __m256 mul1 = _mm256_mul_ps(a1, b1);
            sum = _mm256_add_ps(sum, mul1);

            __m256 a2 = _mm256_load_ps(a + i + 16);
            __m256 b2 = _mm256_load_ps(b + i + 16);
            __m256 mul2 = _mm256_mul_ps(a2, b2);
            sum = _mm256_add_ps(sum, mul2);

            __m256 a3 = _mm256_load_ps(a + i + 24);
            __m256 b3 = _mm256_load_ps(b + i + 24);
            __m256 mul3 = _mm256_mul_ps(a3, b3);
            sum = _mm256_add_ps(sum, mul3);
        }

        // Horizontal Sum of the AVX register
        // [f0, f1, ... f7] -> scalar
        float buffer[8];
        _mm256_store_ps(buffer, sum);
        float total = 0.0f;
        for (int k = 0; k < 8; ++k) total += buffer[k];

        // Handle remainder
        for (; i < size; ++i) {
            total += a[i] * b[i];
        }

        return total;
    }

    /**
     * @brief Computes Cosine Similarity.
     * Sim(A, B) = (A . B) / (|A| * |B|)
     * Optimized: Pre-compute norms if possible.
     */
    float cosine_similarity(const float* a, const float* b, size_t size) {
        float dot = dot_product_avx2(a, b, size);
        float norm_a = std::sqrt(dot_product_avx2(a, a, size));
        float norm_b = std::sqrt(dot_product_avx2(b, b, size));

        if (norm_a == 0 || norm_b == 0) return 0.0f;
        return dot / (norm_a * norm_b);
    }

    /**
     * @brief Quantized 8-bit Dot Product (AVX2).
     * Input: int8_t vectors.
     * Use Case: Embedding storage reduction (4x smaller than float32).
     */
    int32_t dot_product_int8(const int8_t* a, const int8_t* b, size_t size) {
        // ... (Simplified for this file block, would utilize _mm256_maddubs_epi16)
        // Note: _mm256_maddubs_epi16 multiplies uint8 * int8.
        // Need sign handling logic.

        // Scalar Fallback for prototype completeness
        int32_t sum = 0;
        for (size_t i = 0; i < size; ++i) {
            sum += (int32_t)a[i] * (int32_t)b[i];
        }
        return sum;
    }

} // namespace math
} // namespace aion
