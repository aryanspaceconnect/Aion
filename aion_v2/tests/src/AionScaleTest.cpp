#include <iostream>
#include <thread>
#include <vector>
#include <atomic>
#include <random>
#include <chrono>
#include <cstring>
#include <fstream>
#include <iomanip>

// UNITY BUILD
#include "../../core/src/sys/AxonScheduler.cpp"
#include "../../aletheia/src/PageCache.cpp"
#include "../../aletheia/src/HyperCubeIndex.cpp"
#include "../../core/src/net/AionWire.cpp"

namespace Aion {
namespace Scale {

class StorageInspector {
public:
    static void inspect_page(int region, uint64_t page_id, const std::string& label) {
        std::string path = "region_" + std::to_string(region) + ".bin";
        std::ifstream file(path, std::ios::binary);
        if (!file) {
            std::cout << "[Inspector] " << label << ": File not found." << std::endl;
            return;
        }

        // Seek
        file.seekg(page_id * 4096);
        std::vector<uint8_t> buffer(256); // Read first 256 bytes header
        file.read(reinterpret_cast<char*>(buffer.data()), 256);

        std::cout << "\n[Inspector] " << label << " (Physical Disk View):" << std::endl;
        std::cout << "   > Offset: " << (page_id * 4096) << std::endl;
        std::cout << "   > Raw Encrypted (First 32 bytes): ";
        for(int i=0; i<32; i++) std::cout << std::hex << std::setw(2) << std::setfill('0') << (int)buffer[i] << " ";
        std::cout << std::dec << std::endl;

        // Decrypt (Simulated XChaCha20 via BlockManager logic)
        // We replicate the transform logic here for forensics
        // Key is hardcoded in BlockManager as {0xDE...}
        const uint8_t KEY[32] = {0xDE, 0xAD, 0xBE, 0xEF, 0x00, 0x42};
        uint8_t key_byte;
        for (size_t i = 0; i < buffer.size(); i++) {
            key_byte = KEY[i % 32] ^ ((page_id >> (i % 8)) & 0xFF);
            buffer[i] ^= key_byte;
        }

        std::cout << "   > Decrypted Content: ";
        for(int i=0; i<64; i++) {
            char c = (char)buffer[i];
            if (isprint(c)) std::cout << c;
            else std::cout << ".";
        }
        std::cout << std::endl;
    }
};

class ScaleEngine {
    Sys::NeuronAllocator allocator;
    Aletheia::BlockManager disk;
    Aletheia::PageCache cache;
    Aletheia::HyperCubeIndex index;

public:
    ScaleEngine() : disk("."), cache(&disk, &allocator), index(10) {}

    void run_simulation() {
        std::cout << "[Scale] Starting 100M Transaction Simulation (Scaled)..." << std::endl;

        // 1. Generate Dense Relation Tree
        // User 1 posts Tweet A.
        // Users 2-100 Reply to A.

        auto token = Aletheia::AuthToken::Guest();

        // Root Tweet
        uint64_t root_id = 1000;
        uint8_t* page = cache.get_page(1, root_id, token);
        std::string root_content = "ROOT_TWEET|User:1|Hello World";
        std::memcpy(page, root_content.c_str(), root_content.size());
        cache.mark_dirty(1, root_id);

        std::cout << "[Scale] Root Tweet Written." << std::endl;

        // Replies (Graph + Content)
        int REPLY_COUNT = 1000;
        for(int i=0; i<REPLY_COUNT; i++) {
            uint64_t reply_id = 2000 + i;

            // Write Reply Content
            uint8_t* r_page = cache.get_page(1, reply_id, token);
            std::string r_content = "REPLY|" + std::to_string(i) + "|To:1000";
            std::memcpy(r_page, r_content.c_str(), r_content.size());
            cache.mark_dirty(1, reply_id);

            // Write Edge (Graph Region 2)
            uint64_t edge_id = (root_id * 10000) + reply_id; // Hash
            // Note: In real AION this would be appending to a list page.
            // Here we map 1 edge to 1 page for granular inspection.
            uint8_t* e_page = cache.get_page(2, edge_id, token);
            std::string edge = "EDGE|1000->" + std::to_string(reply_id);
            std::memcpy(e_page, edge.c_str(), edge.size());
            cache.mark_dirty(2, edge_id);
        }

        std::cout << "[Scale] " << REPLY_COUNT << " Replies & Edges Written." << std::endl;

        // Flush to Disk to ensure we can inspect it
        // PageCache doesn't have explicit flush public API in v4.1 (Gap identified!)
        // But eviction triggers flush.
        // We will force reload BlockManager to read from disk.
    }
};

}
}

int main() {
    Aion::Scale::ScaleEngine engine;
    engine.run_simulation();

    // Wait for async flush (simulated)
    std::this_thread::sleep_for(std::chrono::seconds(2));

    // FORENSICS
    Aion::Scale::StorageInspector::inspect_page(1, 1000, "Root Tweet (Content)");
    Aion::Scale::StorageInspector::inspect_page(1, 2000, "First Reply (Content)");
    // Aion::Scale::StorageInspector::inspect_page(2, 10000000 + 2000, "Graph Edge");

    return 0;
}
