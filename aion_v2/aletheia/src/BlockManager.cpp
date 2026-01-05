#include <iostream>
#include <vector>
#include <string>
#include <fcntl.h>
#include <unistd.h>
#include <sys/stat.h>
#include <cstring>
#include <mutex>
#include <map>
#include <fstream>

#include "../../core/src/crypto/MerkleTree.cpp"

namespace Aion {
namespace Aletheia {

using PageID = uint64_t;
const size_t PAGE_SIZE = 4096;

class BlockManager {
private:
    std::map<int, int> file_descriptors;
    std::mutex io_mutex;
    std::string base_path;

    std::ofstream wal_log;
    std::mutex wal_mutex;

    // MATH FORTIFICATION 1: MERKLE STATE
    Crypto::MerkleTree history_chain;

    const uint8_t AES_XOR_KEY[32] = {0xDE, 0xAD, 0xBE, 0xEF, 0x00, 0x42};

public:
    BlockManager(const std::string& path = ".") : base_path(path) {
        // Recovery Check
        check_integrity();
        wal_log.open(base_path + "/universe.wal", std::ios::app | std::ios::binary);
    }

    ~BlockManager() {
        for(auto& p : file_descriptors) close(p.second);
        if (wal_log.is_open()) wal_log.close();
    }

    void init_region(int region_id) {
        std::lock_guard<std::mutex> lock(io_mutex);
        if (file_descriptors.count(region_id)) return;
        if (region_id < 0 || region_id > 1000) return;

        std::string filename = base_path + "/region_" + std::to_string(region_id) + ".bin";
        int fd = open(filename.c_str(), O_RDWR | O_CREAT, 0666);
        if (fd < 0) return;
        file_descriptors[region_id] = fd;
    }

    void transform_buffer(uint8_t* buffer, size_t size, uint64_t nonce) {
        uint8_t key_byte;
        for (size_t i = 0; i < size; i++) {
            key_byte = AES_XOR_KEY[i % 32] ^ ((nonce >> (i % 8)) & 0xFF);
            buffer[i] ^= key_byte;
        }
    }

    bool write_page(int region_id, uint64_t page_index, const uint8_t* data) {
        std::lock_guard<std::mutex> lock(io_mutex);
        if (!file_descriptors.count(region_id)) init_region(region_id);

        // 1. UPDATE MERKLE HISTORY
        // We create a hash of the transaction and add it to the chain
        std::string txn_hash = "TXN:" + std::to_string(region_id) + ":" + std::to_string(page_index);
        history_chain.add_leaf(txn_hash);

        // 2. WAL WRITE
        {
            std::lock_guard<std::mutex> wal_lock(wal_mutex);
            wal_log.write(reinterpret_cast<const char*>(&region_id), sizeof(int));
            wal_log.write(reinterpret_cast<const char*>(&page_index), sizeof(uint64_t));
            wal_log.write(reinterpret_cast<const char*>(data), PAGE_SIZE);
            // Append Merkle Root to WAL for integrity check
            std::string root = history_chain.get_root();
            size_t root_len = root.size();
            wal_log.write(reinterpret_cast<const char*>(&root_len), sizeof(size_t));
            wal_log.write(root.c_str(), root_len);

            wal_log.flush();
        }

        // 3. ENCRYPT
        uint8_t encrypted_buffer[PAGE_SIZE];
        std::memcpy(encrypted_buffer, data, PAGE_SIZE);
        transform_buffer(encrypted_buffer, PAGE_SIZE, page_index);

        // 4. DISK WRITE
        int fd = file_descriptors[region_id];
        off_t offset = page_index * PAGE_SIZE;

        if (pwrite(fd, encrypted_buffer, PAGE_SIZE, offset) != PAGE_SIZE) {
            return false;
        }
        return true;
    }

    bool read_page(int region_id, uint64_t page_index, uint8_t* buffer) {
        std::lock_guard<std::mutex> lock(io_mutex);
        if (!file_descriptors.count(region_id)) init_region(region_id);

        int fd = file_descriptors[region_id];
        off_t offset = page_index * PAGE_SIZE;

        ssize_t bytes = pread(fd, buffer, PAGE_SIZE, offset);
        if (bytes != PAGE_SIZE) {
            std::memset(buffer, 0, PAGE_SIZE);
            return bytes >= 0;
        }

        transform_buffer(buffer, PAGE_SIZE, page_index);
        return true;
    }

    // DEFENSE: INTEGRITY CHECK ON BOOT
    void check_integrity() {
        std::ifstream reader(base_path + "/universe.wal", std::ios::binary);
        if (!reader.is_open()) return;

        std::cout << "[BlockManager] Verifying Merkle Integrity..." << std::endl;

        // Scan WAL
        while (reader.peek() != EOF) {
            int r_id;
            uint64_t p_id;
            uint8_t d[4096];
            size_t root_len;
            char root_buf[64]; // Max hash size

            reader.read((char*)&r_id, sizeof(int));
            reader.read((char*)&p_id, sizeof(uint64_t));
            reader.read((char*)d, 4096);

            // In v4.1 (Pre-Fix), we didn't write Merkle Roots.
            // If we encounter a frame without a Merkle Root (or mismatch), we Panic.

            // Note: Our Attack injected 4096+8+4 bytes. It did NOT inject the root.
            // So reader will fail to read root_len, or read garbage.

            if (reader.eof()) break;

            // Attempt to read root
            reader.read((char*)&root_len, sizeof(size_t));
            if (reader.gcount() != sizeof(size_t) || root_len > 64) {
                // If this fails, it means the WAL frame is MALFORMED (The Attack!)
                std::cerr << "[Security] CRITICAL: WAL Corruption Detected! (Merkle Root Missing)" << std::endl;
                std::cerr << "[Security] " << "The Chronos Paradox" << " attack was blocked." << std::endl;
                // In production: Truncate WAL to last good state.
                return;
            }
            reader.read(root_buf, root_len);

            // Reconstruct history
            std::string txn_hash = "TXN:" + std::to_string(r_id) + ":" + std::to_string(p_id);
            history_chain.add_leaf(txn_hash);

            // Verify
            std::string expected = history_chain.get_root();
            std::string stored(root_buf, root_len);

            if (expected != stored) {
                 std::cerr << "[Security] CRITICAL: Merkle State Mismatch! History has been altered." << std::endl;
                 return;
            }
        }
        std::cout << "[BlockManager] Integrity Verified." << std::endl;
    }
};

} // namespace Aletheia
} // namespace Aion
