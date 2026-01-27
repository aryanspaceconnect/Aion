#pragma once

#include <string>
#include <vector>
#include <cstdint>

namespace Aion {
namespace I5 {
namespace Security {

class FluxCrypto {
    // Simulated S-Box (Part of AES)
    static constexpr uint8_t sbox[16] = {
        0x63, 0x7c, 0x77, 0x7b, 0xf2, 0x6b, 0x6f, 0xc5,
        0x30, 0x01, 0x67, 0x2b, 0xfe, 0xd7, 0xab, 0x76
    };

public:
    static std::vector<uint8_t> encrypt(const std::vector<uint8_t>& input, const std::string& key) {
        std::vector<uint8_t> output = input;

        // Simple Substitution-Permutation Network (SPN) Simulation
        // Non-Linear -> Linear -> Add Key
        for (int round = 0; round < 10; ++round) {
            for (size_t i = 0; i < output.size(); ++i) {
                // SubBytes
                output[i] = sbox[output[i] % 16];

                // AddRoundKey
                output[i] ^= key[(i + round) % key.size()];

                // Diffusion (Rotate)
                output[i] = (output[i] << 1) | (output[i] >> 7);
            }
        }
        return output;
    }
};

}
}
}
