#include <iostream>
#include <thread>
#include <vector>
#include <atomic>
#include <random>
#include <cassert>
#include <mutex>
#include <chrono>

// UNITY BUILD - Updated to use PageCache/BlockManager
#include "../../core/src/sys/AxonScheduler.cpp"
#include "../../aletheia/src/PageCache.cpp"
#include "../../aletheia/src/DNAStorage.cpp"
#include "../../core/src/MetabolicBuffer.cpp"

namespace Aion {
namespace Test {

class AionGauntlet {
public:
    static void RunChaos() {
        std::cout << "[Gauntlet] Initiating Darwinian Stress Test (Unified Engine)..." << std::endl;

        // 1. Hardware Oracle
        auto profile = Sys::HardwareOracle::scan();
        Sys::HardwareOracle::print_report(profile);

        // 2. Scheduler Stress
        std::cout << "[Gauntlet] Spawning 100 Thoughts..." << std::endl;
        std::atomic<int> completed{0};
        for(int i=0; i<100; i++) {
            Sys::spawn_thought([&completed]() {
                int x=0; for(int j=0;j<100;j++) x+=j;
                completed++;
            });
        }
        std::thread t([](){ Sys::get_scheduler().run(); });
        while(completed < 100) std::this_thread::sleep_for(std::chrono::milliseconds(10));
        Sys::get_scheduler().shutdown();
        t.join();
        std::cout << "[Gauntlet] Scheduler Survived." << std::endl;

        // 3. DNA Storage
        std::cout << "[Gauntlet] Testing DNA Storage..." << std::endl;
        std::vector<uint8_t> dna_data = {0xAA, 0xBB};
        auto enc = Aletheia::DNAStorage::encode(dna_data);
        enc[0] ^= 0xFF; // Mutate
        if(Aletheia::DNAStorage::verify_and_heal(enc)) {
            std::cout << "[Gauntlet] DNA Self-Repair Successful." << std::endl;
        } else {
            std::cerr << "[Gauntlet] DNA REPAIR FAILED!" << std::endl;
            exit(1);
        }

        // 4. Functional Retrieval Test (Unified BlockManager)
        std::cout << "[Gauntlet] Testing Paged Retrieval..." << std::endl;
        Sys::NeuronAllocator allocator;
        Aletheia::BlockManager disk(".");
        Aletheia::PageCache cache(&disk, &allocator);

        // Write
        auto token = Aletheia::AuthToken::Guest();
        uint8_t* page = cache.get_page(1, 42, token); // Region 1, Page 42
        if (page) {
             std::string data = "Elon Musk";
             std::memcpy(page, data.c_str(), data.size());
             cache.mark_dirty(1, 42);
        }

        // Read
        uint8_t* read_page = cache.get_page(1, 42, token);
        std::string result(reinterpret_cast<char*>(read_page));

        // Note: result might have trailing zeros, check substring
        if (result.find("Elon Musk") == 0) {
             std::cout << "[Gauntlet] Memory Recall Successful: " << result.substr(0, 9) << std::endl;
        } else {
             std::cerr << "[Gauntlet] MEMORY CORRUPTION DETECTED!" << std::endl;
             std::cerr << "Expected 'Elon Musk', got '" << result << "'" << std::endl;
             exit(1);
        }

        std::cout << "[Gauntlet] ALL SYSTEMS NOMINAL. REVOLUTION READY." << std::endl;
    }
};

} // namespace Test
} // namespace Aion

int main() {
    Aion::Test::AionGauntlet::RunChaos();
    return 0;
}
