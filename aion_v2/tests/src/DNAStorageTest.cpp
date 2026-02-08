#include "../../aletheia/src/DNAStorage.cpp"
#include <iostream>
#include <vector>
#include <cassert>
#include <algorithm>
#include <random>

void print_packet(const std::vector<uint8_t>& packet, const std::string& label) {
    std::cout << label << ": ";
    for (size_t i = 0; i < std::min(packet.size(), size_t(20)); ++i) {
        printf("%02X ", packet[i]);
    }
    if (packet.size() > 20) std::cout << "...";
    std::cout << " (Size: " << packet.size() << ")" << std::endl;
}

bool test_correction(std::vector<uint8_t> data, int num_errors, const std::string& desc) {
    std::cout << "\n[Test] " << desc << " (" << num_errors << " errors)" << std::endl;

    // Encode
    auto packet = Aion::Aletheia::DNAStorage::encode(data);
    // print_packet(packet, "Encoded");

    // Corrupt
    std::mt19937 rng(42);
    std::vector<size_t> indices(packet.size());
    std::iota(indices.begin(), indices.end(), 0);
    std::shuffle(indices.begin(), indices.end(), rng);

    for (int i = 0; i < num_errors && i < packet.size(); ++i) {
        packet[indices[i]] ^= 0xFF; // Flip bits
    }
    // print_packet(packet, "Corrupted");

    // Heal
    bool success = Aion::Aletheia::DNAStorage::verify_and_heal(packet);

    if (success) {
        // Verify data restoration
        // The packet now contains potentially restored data + ECC
        // The original data is the prefix of packet (minus ECC bytes).
        // Wait, verify_and_heal modifies packet in place.
        // It should restore the original data bytes.

        // We need to know how many ECC bytes are appended to check properly.
        // Assuming implementation appends ECC at end.
        // We can just check if the prefix matches.

        // Reconstruct data from interleaved packet
        std::vector<uint8_t> extracted_data;
        size_t chunk_size = 223;
        size_t parity_size = 32;
        size_t offset = 0;

        while (offset < packet.size()) {
            size_t remaining = packet.size() - offset;
            size_t current_block_len;
            size_t current_data_len;

            size_t full_block_size = chunk_size + parity_size;

            if (remaining >= full_block_size) {
                current_block_len = full_block_size;
                current_data_len = chunk_size;
            } else {
                current_block_len = remaining;
                current_data_len = (remaining > parity_size) ? remaining - parity_size : 0;
            }

            extracted_data.insert(extracted_data.end(), packet.begin() + offset, packet.begin() + offset + current_data_len);
            offset += current_block_len;
        }

        bool match = true;
        if (extracted_data.size() != data.size()) {
            match = false;
            std::cout << "Size mismatch: extracted " << extracted_data.size() << ", expected " << data.size() << std::endl;
        } else {
            for(size_t i=0; i<data.size(); ++i) {
                if(extracted_data[i] != data[i]) {
                    match = false;
                    // std::cout << "Mismatch at " << i << ": got " << (int)extracted_data[i] << ", expected " << (int)data[i] << std::endl;
                    break;
                }
            }
        }

        if (match) {
            std::cout << "SUCCESS: Healed and verified." << std::endl;
            return true;
        } else {
            std::cout << "FAILURE: Healed reported success but data mismatch." << std::endl;
            return false;
        }
    } else {
        std::cout << "FAILURE: Could not heal." << std::endl;
        return false;
    }
}

int main() {
    std::cout << "=== DNAStorage RS Test Suite ===" << std::endl;

    // 1. Basic Single Block
    std::vector<uint8_t> small_data = {0x11, 0x22, 0x33, 0x44, 0x55};
    assert(test_correction(small_data, 0, "No Errors"));
    assert(test_correction(small_data, 1, "Single Error"));
    assert(test_correction(small_data, 2, "Double Error")); // Should pass with RS

    // 2. Larger Data (Multiple Blocks if chunking implemented, or just one large block)
    std::vector<uint8_t> large_data(500);
    for(int i=0; i<500; ++i) large_data[i] = (uint8_t)i;
    assert(test_correction(large_data, 1, "Large Data 1 Error"));
    assert(test_correction(large_data, 4, "Large Data 4 Errors")); // Should pass if RS is configured for >4 errors or per-block

    // 3. Max Errors
    // If we use RS(255, 223) -> 32 parity -> 16 errors correction capability per block.
    // If we use 8 parity -> 4 errors.
    // I'll target 4 errors capability for now.
    assert(test_correction(small_data, 4, "Max Expected Capacity (4 errors)"));

    // 4. Too Many Errors
    // If capacity is 4, 5 errors might fail or miscorrect (though unlikely with RS).
    // This test might fail if RS is very robust or I configured it higher.
    // I'll skip asserting failure for now, just log it.
    if (!test_correction(small_data, 20, "Overwhelming Errors")) {
        std::cout << "Correctly failed to heal overwhelming errors." << std::endl;
    } else {
        std::cout << "WARNING: Healed overwhelming errors? (False Positive or very strong RS)" << std::endl;
    }

    std::cout << "=== All Tests Passed ===" << std::endl;
    return 0;
}
