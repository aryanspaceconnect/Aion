#include <vector>
#include <cstdint>
#include <iostream>
#include <numeric>
#include <array>
#include <algorithm>
#include <stdexcept>

namespace Aion {
namespace Aletheia {

// Reed-Solomon Implementation
// Field: GF(2^8) with Primitive Polynomial 0x11D (285)
// Block Size (N): 255
// Data Size (K): 223
// Parity Size (2t): 32
// Error Correction Capability (t): 16 symbols

namespace RS {

    class GaloisField {
    public:
        static const int FIELD_SIZE = 256;
        static const int PRIMITIVE_POLY = 0x11D; // x^8 + x^4 + x^3 + x^2 + 1

        static uint8_t exp[FIELD_SIZE * 2];
        static uint8_t log[FIELD_SIZE];
        static bool initialized;

        static void init() {
            if (initialized) return;

            int x = 1;
            for (int i = 0; i < FIELD_SIZE - 1; i++) {
                exp[i] = x;
                log[x] = i;
                x <<= 1;
                if (x & FIELD_SIZE) {
                    x ^= PRIMITIVE_POLY;
                }
            }
            // Duplicate exp table for easier multiplication handling
            for (int i = FIELD_SIZE - 1; i < FIELD_SIZE * 2; i++) {
                exp[i] = exp[i - (FIELD_SIZE - 1)];
            }
            initialized = true;
        }

        static uint8_t add(uint8_t a, uint8_t b) {
            return a ^ b;
        }

        static uint8_t sub(uint8_t a, uint8_t b) {
            return a ^ b;
        }

        static uint8_t mul(uint8_t a, uint8_t b) {
            if (a == 0 || b == 0) return 0;
            return exp[log[a] + log[b]];
        }

        static uint8_t div(uint8_t a, uint8_t b) {
            if (b == 0) throw std::runtime_error("Division by zero in GF(2^8)");
            if (a == 0) return 0;
            // log[a] - log[b] + 255 mod 255
            return exp[(log[a] + FIELD_SIZE - 1 - log[b]) % (FIELD_SIZE - 1)];
        }

        static uint8_t pow(uint8_t a, int n) {
            if (n == 0) return 1;
            if (a == 0) return 0;
            int log_res = (log[a] * n) % (FIELD_SIZE - 1);
            return exp[log_res];
        }

        static uint8_t inverse(uint8_t a) {
            if (a == 0) throw std::runtime_error("Inverse of zero in GF(2^8)");
            return exp[FIELD_SIZE - 1 - log[a]];
        }
    };

    // Static member definitions
    uint8_t GaloisField::exp[GaloisField::FIELD_SIZE * 2];
    uint8_t GaloisField::log[GaloisField::FIELD_SIZE];
    bool GaloisField::initialized = false;

    class ReedSolomon {
        static const int N = 255;
        static const int K = 223;
        static const int PARITY_LEN = N - K; // 32

        std::vector<uint8_t> generator_poly;

    public:
        ReedSolomon() {
            GaloisField::init();
            build_generator();
        }

        void build_generator() {
            generator_poly = {1};
            for (int i = 0; i < PARITY_LEN; i++) {
                // multiply (x - alpha^i) => (x + alpha^i) in GF(2^m)
                // poly = poly * (x + exp[i])
                std::vector<uint8_t> next_poly(generator_poly.size() + 1, 0);

                for (size_t j = 0; j < generator_poly.size(); j++) {
                    // x term: shift existing coeff
                    next_poly[j + 1] = GaloisField::add(next_poly[j + 1], generator_poly[j]);

                    // constant term: multiply existing coeff by alpha^i
                    uint8_t root = GaloisField::exp[i];
                    uint8_t term = GaloisField::mul(generator_poly[j], root);
                    next_poly[j] = GaloisField::add(next_poly[j], term);
                }
                generator_poly = next_poly;
            }
        }

        // Encode a single block
        // Input: data (size <= K)
        // Output: Parity bytes (size = PARITY_LEN)
        std::vector<uint8_t> encode_block(const std::vector<uint8_t>& data) {
            std::vector<uint8_t> msg = data;
            // Standard systematic encoding:
            // Input polynomial M(x) shifted by x^(N-K).
            // Remainder R(x) = (M(x) * x^(N-K)) % G(x).
            // Codeword = M(x) * x^(N-K) + R(x). (Systematic)
            // Parity is R(x).

            std::vector<uint8_t> parity(PARITY_LEN, 0);

            for (size_t i = 0; i < data.size(); i++) {
                uint8_t coef = data[i];
                uint8_t feedback = GaloisField::add(coef, parity[PARITY_LEN - 1]); // LFSR feedback

                // Shift parity register
                for (int j = PARITY_LEN - 1; j > 0; j--) {
                    uint8_t term = GaloisField::mul(generator_poly[j], feedback);
                    parity[j] = GaloisField::add(parity[j-1], term);
                }
                // First parity byte
                parity[0] = GaloisField::mul(generator_poly[0], feedback);
            }

            // Parity bytes in register correspond to coefficients of R(x).
            // parity[0] is coeff of x^0, parity[31] is coeff of x^31.
            // Systematic form appends R(x) such that we read high powers first?
            // No, usually we append [R_31, R_30, ... R_0].
            // This treats the codeword as M(x) * x^2t + R(x).
            // The first byte of R part should be coefficient of x^(2t-1).
            // parity[PARITY_LEN-1] is coeff of x^(2t-1) (highest in remainder).
            // So we need to reverse it to append correctly (if we want high-degree first).
            std::reverse(parity.begin(), parity.end());
            return parity;
        }

        // Decode and correct a single block
        // Input: block (Data + Parity)
        // Returns: true if successful, corrected block in place.
        bool decode_block(std::vector<uint8_t>& block) {
            // 1. Calculate Syndromes
            std::vector<uint8_t> syndromes(PARITY_LEN);
            bool all_zero = true;
            for (int i = 0; i < PARITY_LEN; i++) {
                uint8_t val = 0;
                // Evaluate polynomial at alpha^i
                // Horner's method
                // Poly: D[0]x^(N-1) + ... + D[N-1]
                // We assume block is [Data... Parity...]
                // Data length? The block passed includes padding or shortened?
                // The block passed is the received bytes.
                // If it's shortened, we treat it as if it had zeros at the front (or back depending on convention).
                // Standard: Zero padding at the START (high order coeffs).
                // But our encode_block processed data bytes first.
                // If we used a standard LFSR, we effectively treated data as high order coeffs.
                // So for decoding, we must process bytes in same order.

                // Evaluate at alpha^i
                uint8_t x = GaloisField::exp[i];
                for (uint8_t coef : block) {
                    val = GaloisField::add(GaloisField::mul(val, x), coef);
                }
                syndromes[i] = val;
                if (val != 0) all_zero = false;
            }

            if (all_zero) return true; // No errors

            // 2. Berlekamp-Massey Algorithm to find Error Locator Polynomial
            std::vector<uint8_t> sigma = {1}; // Error locator
            std::vector<uint8_t> omega = {1}; // Error evaluator (not strictly needed if we use Forney, but useful)
            // Actually standard BM finds sigma.

            std::vector<uint8_t> B = {1}; // Previous sigma
            int L = 0; // Current degree of sigma

            // We need to keep track of "m" (iterations since last update)?
            // Standard BM:
            // For r = 0 to 2t-1:
            //   delta = sum(sigma_j * S_{r-j})
            //   ...

            // To handle the "shift" in B correctly:
            // B(x) is actually x * B(x) conceptually at each step where we don't update L.
            // Let's use explicit vectors.

            for (int r = 0; r < PARITY_LEN; r++) {
                // Calculate discrepancy delta
                uint8_t delta = syndromes[r];
                for (size_t j = 1; j < sigma.size(); j++) {
                    delta = GaloisField::add(delta, GaloisField::mul(sigma[j], syndromes[r-j]));
                }

                // Shift B: B(x) = x * B(x)
                B.insert(B.begin(), 0);

                if (delta != 0) {
                    std::vector<uint8_t> T = sigma;

                    // sigma(x) = sigma(x) - delta * B(x)
                    // Ensure size match
                    if (sigma.size() < B.size()) sigma.resize(B.size(), 0);

                    for (size_t j = 0; j < B.size(); j++) {
                        uint8_t term = GaloisField::mul(delta, B[j]);
                        sigma[j] = GaloisField::add(sigma[j], term);
                    }

                    if (2 * L <= r) {
                        // Update L, and B becomes old sigma / delta
                        L = r + 1 - L;
                        // B = T / delta
                        uint8_t inv_delta = GaloisField::inverse(delta);
                        B = T;
                        for (size_t j = 0; j < B.size(); j++) {
                            B[j] = GaloisField::mul(B[j], inv_delta);
                        }
                    }
                }
            }

            // 3. Chien Search to find roots of sigma(x) -> Error locations
            // sigma(x) = 1 + s1*x + s2*x^2 + ...
            // Roots are inverses of error locations.
            // If sigma(alpha^-i) == 0, then alpha^i is an error location.
            // Location i corresponds to x^(N-1-i).
            // We check all positions in the block.

            std::vector<int> error_locations;
            int degree_sigma = sigma.size() - 1;

            // Check for positions from 0 to block.size() - 1
            // But mathematically, positions are related to powers of alpha.
            // Our block is coefficients of polynomial:
            // C(x) = b[0]x^(len-1) + b[1]x^(len-2) + ... + b[len-1]
            // We need to check alpha^j for j corresponding to valid positions.
            // Usually j goes from (Total_N - 1) down to (Total_N - block.size()).
            // But since we use shortened code, we effectively have zeros at front.
            // Standard RS(255, 223): positions are 254 down to 0.
            // Shortened: we use positions corresponding to the actual data.
            // If block size is S, we assume it's the last S bytes of the 255-byte codeword?
            // No, usually shortened code uses the *last* coefficients (low powers) or *first* (high powers).
            // Systematic encoding usually puts data at high powers.
            // So for block size S, we have data at x^(S-1) ... x^0?
            // If S < 255, we assume x^254 ... x^S are zero.
            // Wait, syndromes were calculated using alpha^0 ... alpha^31.
            // Evaluation is C(alpha^i).
            // If we assume padding at the beginning (high powers), then the actual data occupies x^(S-1) to x^0.
            // Wait, actually Shortened Code usually means we take RS(255, 223) and set first (223-K) data bytes to zero.
            // Then we transmit the remaining K data bytes + 32 parity bytes.
            // The positions of the K data bytes are indices (223-K) to 222 in the original data block?
            // Or typically we map the S bytes to x^(S-1)...x^0.
            // Let's stick to the interpretation:
            // The block we have is treated as a polynomial.
            // P(x) = block[0]x^(len-1) + ... + block[len-1]x^0.
            // We evaluate this at alpha^j.
            // So error at index `k` (0-based in block) corresponds to term x^(len-1-k).
            // So we need to find roots of sigma(x) of form alpha^-(len-1-k).
            // i.e., sigma(alpha^-(len-1-k)) = 0.
            // Or evaluating sigma at X, checking if X is inverse of location.

            for (int i = 0; i < block.size(); i++) {
                // Position power: p = len - 1 - i
                // Check if alpha^-p is a root.
                // alpha^-p = alpha^(255 - p) (since alpha^255 = 1)
                // Let X = alpha^(255 - (block.size() - 1 - i)) = alpha^(256 - block.size() + i)?
                // No. 255-p.

                int p = block.size() - 1 - i;
                uint8_t X = GaloisField::exp[(GaloisField::FIELD_SIZE - 1 - p) % (GaloisField::FIELD_SIZE - 1)];

                // Eval sigma(X)
                uint8_t val = 0;
                for (int j = degree_sigma; j >= 0; j--) {
                    val = GaloisField::mul(val, X);
                    val = GaloisField::add(val, sigma[j]);
                }

                if (val == 0) {
                    error_locations.push_back(i);
                }
            }

            // Check if roots match degree of sigma
            if (error_locations.size() != L) {
                return false; // Failed to find all roots or found spurious ones
            }

            // 4. Forney Algorithm to calculate error magnitudes
            // Omega(x) = S(x) * Sigma(x) mod x^2t
            // S(x) = Syndromes polynomial = S_0 + S_1 x + ...
            // We compute Omega directly.

            std::vector<uint8_t> Omega(PARITY_LEN, 0);
            for (int i = 0; i < PARITY_LEN; i++) {
                for (int j = 0; j <= i && j < sigma.size(); j++) {
                    uint8_t term = GaloisField::mul(syndromes[i-j], sigma[j]);
                    Omega[i] = GaloisField::add(Omega[i], term);
                }
            }

            // For each error location X^-1 (which corresponds to position p):
            // Y = - X * Omega(X^-1) / Sigma'(X^-1)
            // X^-1 is the root we found. X is the location locator (alpha^p).
            // Wait, standard formula:
            // Error value at location X is:
            // Y_j = - X_j * Omega(X_j^-1) / Sigma'(X_j^-1)  <-- This depends on definition.
            // Let's use: E_j = Omega(X_j^(-1)) / Sigma'(X_j^(-1))
            // Where X_j is the error locator (alpha^p).
            // Note: Sigma'(x) formal derivative.
            // In GF(2^m), derivative of even powers is 0, odd is coeff.

            for (int pos_idx : error_locations) {
                int p = block.size() - 1 - pos_idx;
                uint8_t X = GaloisField::exp[p]; // The error locator
                uint8_t X_inv = GaloisField::inverse(X);

                // Evaluate Omega(X_inv)
                uint8_t num = 0;
                for (int j = PARITY_LEN - 1; j >= 0; j--) {
                    num = GaloisField::mul(num, X_inv);
                    num = GaloisField::add(num, Omega[j]);
                }

                // Evaluate Sigma'(X_inv)
                // Sigma'(x) contains only odd terms of Sigma
                uint8_t den = 0;
                for (int j = sigma.size() - 1; j >= 0; j--) {
                    if (j % 2 == 1) { // odd terms
                        // term is j * sigma[j] * x^(j-1)
                        // in GF(2^8), j is odd -> j%2=1 -> coeff is 1.
                        // so we sum sigma[j] * x^(j-1)
                        // standard poly eval logic is harder here because powers skip.
                        // Let's just sum directly.
                        uint8_t term = GaloisField::mul(sigma[j], GaloisField::pow(X_inv, j - 1));
                        den = GaloisField::add(den, term);
                    }
                }

                if (den == 0) return false; // Should not happen for valid roots

                // Forney with b=0: Error Value = X * Omega(X^-1) / Sigma'(X^-1)
                uint8_t val = GaloisField::div(num, den);
                uint8_t Y = GaloisField::mul(X, val);

                // Apply correction
                block[pos_idx] = GaloisField::add(block[pos_idx], Y);
            }

            return true;
        }
    };

} // namespace RS

class DNAStorage {
public:
    // Append ECC bytes to a data block
    // Returns [Original Data] + [ECC Checksum] (Interleaved for large data)
    static std::vector<uint8_t> encode(const std::vector<uint8_t>& data) {
        if (data.empty()) return {};

        RS::ReedSolomon rs;
        std::vector<uint8_t> result;
        size_t chunk_size = 223; // K

        // Reserve approximate size (data + ~15% overhead)
        result.reserve(data.size() + (data.size() / chunk_size + 1) * 32);

        for (size_t i = 0; i < data.size(); i += chunk_size) {
            size_t len = std::min(chunk_size, data.size() - i);
            std::vector<uint8_t> chunk(data.begin() + i, data.begin() + i + len);

            // Encode
            std::vector<uint8_t> parity = rs.encode_block(chunk);

            // Append data then parity
            result.insert(result.end(), chunk.begin(), chunk.end());
            result.insert(result.end(), parity.begin(), parity.end());
        }

        return result;
    }

    // Verify and attempt to heal
    static bool verify_and_heal(std::vector<uint8_t>& packet) {
        if (packet.empty()) return true;

        RS::ReedSolomon rs;
        size_t chunk_size = 223;
        size_t block_overhead = 32;
        // Total block size is variable because last chunk might be short.
        // We need to parse the packet.
        // We know structure: [Data Chunk][32 Parity][Data Chunk][32 Parity]...
        // But how do we know the size of Data Chunk?
        // Standard RS blocks are fixed size. Shortened are variable.
        // If we just concatenate, we lose the boundary information if the last block is short.
        // BUT: Every block EXCEPT the last one MUST be full size (223).
        // So we can iterate: take 223+32 bytes. If remaining < 255, that's the last block.

        size_t full_block_size = chunk_size + block_overhead;
        std::vector<uint8_t> reconstructed;
        bool healed_any = false;

        // We need to modify packet in-place.
        // But since we might correct errors, we can just rebuild the corrected packet in a new buffer
        // and then swap, OR modify chunks in place and write back.
        // In-place is better to match signature (ref).
        // Since size doesn't change during correction, we can process in place.

        size_t offset = 0;
        while (offset < packet.size()) {
            size_t remaining = packet.size() - offset;
            size_t current_block_len;
            size_t current_data_len;

            if (remaining >= full_block_size) {
                // Assumption: It's a full block unless it's the very last one and exactly full size?
                // If remaining > full_block_size, definitely full block.
                // If remaining == full_block_size, definitely full block.
                // Wait, what if total data was > 223 but last chunk small?
                // e.g. 224 bytes data.
                // Block 1: 223 data + 32 parity. Total 255.
                // Block 2: 1 data + 32 parity. Total 33.
                // Total packet: 288.
                // Loop 1: remaining 288 >= 255. Take 255.
                // Loop 2: remaining 33. Take 33.

                current_block_len = full_block_size;
                current_data_len = chunk_size;
            } else {
                // Short block
                if (remaining <= block_overhead) {
                    // Corrupt or empty data?
                    // If we have only parity bytes or less, we can't really do anything meaningful
                    // or it implies 0 data bytes?
                    // We'll treat it as a block.
                    current_block_len = remaining;
                    current_data_len = remaining > block_overhead ? remaining - block_overhead : 0;
                } else {
                    current_block_len = remaining;
                    current_data_len = remaining - block_overhead;
                }
            }

            // Extract block
            std::vector<uint8_t> block(packet.begin() + offset, packet.begin() + offset + current_block_len);

            // Decode/Heal
            if (!rs.decode_block(block)) {
                std::cout << "[DNAStorage] Critical failure: Unable to repair block at offset " << offset << std::endl;
                return false;
            }

            // Copy back corrected block to packet
            for(size_t i=0; i<current_block_len; ++i) {
                packet[offset + i] = block[i];
            }

            offset += current_block_len;
        }

        return true;
    }
};

} // namespace Aletheia
} // namespace Aion
