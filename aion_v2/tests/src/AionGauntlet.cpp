#include <iostream>
#include <thread>
#include <vector>
#include <atomic>
#include <random>
#include <cassert>
#include <mutex>
#include <chrono>

#include "../../core/src/sys/HardwareOracle.cpp"
#include "../../core/src/sys/AxonScheduler.cpp"
#include "../../core/src/sys/NeuronAllocator.cpp"
#include "../../libaion/src/Curve.cpp"
#include "../../aletheia/src/DNAStorage.cpp"
#include "../../core/src/MetabolicBuffer.cpp"
#include "../../aletheia/src/HyperCubeIndex.cpp"
#include "../../aletheia/src/RegionManager.cpp"

namespace Aion {
namespace Test {

class AionGauntlet {
public:
    static void RunChaos() {
        std::cout << "[Gauntlet] Initiating Darwinian Stress Test..." << std::endl;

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

        // 4. Functional Retrieval Test (The Brain)
        std::cout << "[Gauntlet] Testing Synaptic Retrieval..." << std::endl;
        Aletheia::RegionManager brain;

        // Write
        brain.route_and_store("user_42", "Elon Musk", "user");
        brain.route_and_store("post_88", "We are going to Mars", "content");

        // Read
        std::string user = brain.retrieve("user_42", "user");
        std::string post = brain.retrieve("post_88", "content");

        if (user == "Elon Musk" && post == "We are going to Mars") {
             std::cout << "[Gauntlet] Memory Recall Successful: " << user << " -> " << post << std::endl;
        } else {
             std::cerr << "[Gauntlet] MEMORY CORRUPTION DETECTED!" << std::endl;
             std::cerr << "Expected 'Elon Musk', got '" << user << "'" << std::endl;
             exit(1);
        }

        // 5. HyperCube Index Test
        std::cout << "[Gauntlet] Testing HyperCube Holograph..." << std::endl;
        Aletheia::HyperCubeIndex memory(100);
        std::vector<uint64_t> dims(100, 0); // Origin point
        memory.insert(dims, "complex_query", "pointer_to_truth");

        std::string result;
        bool found = memory.search(dims, "complex_query", result);
        if (found && result == "pointer_to_truth") {
             std::cout << "[Gauntlet] Holographic Search Successful." << std::endl;
        } else {
             std::cerr << "[Gauntlet] HOLOGRAPH FAILED!" << std::endl;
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
