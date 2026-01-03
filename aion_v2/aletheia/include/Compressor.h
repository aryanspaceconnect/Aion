#ifndef ALETHEIA_COMPRESSOR_H
#define ALETHEIA_COMPRESSOR_H

#include <cstdint>
#include <vector>
#include <cstring>
#include <iostream>
#include <immintrin.h>

namespace aion {
namespace storage {

    /**
     * Aion Compressor: High-Performance Integer Compression.
     *
     * FIRST PRINCIPLES:
     * 1. Memory Bandwidth is the bottleneck. Smaller data = Faster scans.
     * 2. Branch Misprediction costs ~15 cycles. Avoid if-else in decoding loops.
     * 3. SIMD can process 4-16 integers per cycle.
     */

    class Compressor {
    public:

        /**
         * @brief VByte Encoding (Variable Byte).
         * Simple, good compression ratio, but branch-heavy decoding.
         * Used for small lists.
         */
        static void vbyte_encode(uint64_t val, std::vector<uint8_t>& out) {
            while (val >= 128) {
                out.push_back((uint8_t)(val & 127) | 128);
                val >>= 7;
            }
            out.push_back((uint8_t)val);
        }

        static uint64_t vbyte_decode(const uint8_t*& ptr) {
            uint64_t val = 0;
            int shift = 0;
            while (true) {
                uint8_t b = *ptr++;
                val |= ((uint64_t)(b & 127) << shift);
                if (!(b & 128)) break;
                shift += 7;
            }
            return val;
        }

        /**
         * @brief Delta Encoding.
         * Stores differences between sorted integers.
         * Input: [100, 105, 108] -> [100, 5, 3]
         */
        static void delta_encode(const std::vector<uint64_t>& in, std::vector<uint64_t>& out) {
            if (in.empty()) return;
            out.push_back(in[0]);
            for (size_t i = 1; i < in.size(); ++i) {
                out.push_back(in[i] - in[i-1]);
            }
        }

        static void delta_decode(const std::vector<uint64_t>& in, std::vector<uint64_t>& out) {
            if (in.empty()) return;
            uint64_t cum = in[0];
            out.push_back(cum);
            for (size_t i = 1; i < in.size(); ++i) {
                cum += in[i];
                out.push_back(cum);
            }
        }

        /**
         * @brief SIMD Bit-Packing (Simplified Frame of Reference).
         * Packs integers into N-bit words.
         * Example: If max delta is 7 (3 bits), pack 32 integers into 3*32 bits.
         */
        static void bitpack_encode(const std::vector<uint32_t>& in, std::vector<uint8_t>& out) {
            // 1. Find max bits needed
            uint32_t max_val = 0;
            for (uint32_t v : in) if (v > max_val) max_val = v;

            uint8_t bits = 0;
            while (max_val > 0) { max_val >>= 1; bits++; }
            if (bits == 0) bits = 1; // Min 1 bit

            out.push_back(bits); // Header

            // 2. Pack
            uint64_t buffer = 0;
            int bits_filled = 0;

            for (uint32_t v : in) {
                buffer |= ((uint64_t)v << bits_filled);
                bits_filled += bits;

                while (bits_filled >= 8) {
                    out.push_back((uint8_t)(buffer & 0xFF));
                    buffer >>= 8;
                    bits_filled -= 8;
                }
            }
            if (bits_filled > 0) {
                out.push_back((uint8_t)(buffer & 0xFF));
            }
        }

        static void bitpack_decode(const uint8_t* ptr, size_t count, std::vector<uint32_t>& out) {
            uint8_t bits = *ptr++;
            uint64_t buffer = 0;
            int bits_filled = 0;
            uint64_t mask = (1ULL << bits) - 1;

            for (size_t i = 0; i < count; ++i) {
                while (bits_filled < bits) {
                    buffer |= ((uint64_t)(*ptr++) << bits_filled);
                    bits_filled += 8;
                }

                out.push_back((uint32_t)(buffer & mask));
                buffer >>= bits;
                bits_filled -= bits;
            }
        }
    };

} // namespace storage
} // namespace aion

#endif // ALETHEIA_COMPRESSOR_H
