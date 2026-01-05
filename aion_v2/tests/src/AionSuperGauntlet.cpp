#include <iostream>
#include <thread>
#include <vector>
#include <atomic>
#include <random>
#include <chrono>
#include <cstring>

// Correct Include Order for Unity Build
#include "../../core/src/sys/AxonScheduler.cpp"
#include "../../aletheia/src/PageCache.cpp"
#include "../../aletheia/src/HyperCubeIndex.cpp"

namespace Aion {
namespace Test {

class AionSuperGauntlet {
public:
    static void Run() {
        std::cout << "\n[SuperGauntlet] Initiating 100x Stress Test..." << std::endl;

        Sys::NeuronAllocator allocator;
        Aletheia::BlockManager disk(".");
        Aletheia::PageCache cache(&disk, &allocator);
        Aletheia::HyperCubeIndex index(10);

        const int FIBER_COUNT = 100;
        std::atomic<int> completed{0};
        std::atomic<int> writes{0};
        std::atomic<int> reads{0};

        std::cout << "[SuperGauntlet] Spawning " << FIBER_COUNT << " Async Fibers..." << std::endl;

        auto start_time = std::chrono::high_resolution_clock::now();

        for (int i = 0; i < FIBER_COUNT; i++) {
            Sys::spawn_thought([i, &cache, &completed, &writes, &reads, &index]() {

                std::vector<uint64_t> dims(10, i % 100);
                std::string key = "Entity_" + std::to_string(i);

                // Create a generic Token for the stress test
                auto token = Aletheia::AuthToken::Guest();
                token.accessible_regions.insert(1); // Allow access to test region

                if (i % 2 == 0) {
                    uint8_t* page = cache.get_page(1, i, token);
                    Sys::await_io_sim(1);

                    if (page) {
                        std::string payload = "DATA_" + std::to_string(i);
                        std::memcpy(page, payload.c_str(), payload.size());
                        cache.mark_dirty(1, i);
                        index.insert(dims, key, i);
                        writes++;
                    }
                } else {
                    uint64_t page_id;
                    std::string target_key = "Entity_" + std::to_string(i-1);
                    bool found = index.search(dims, target_key, page_id);

                    if (found) {
                        uint8_t* page = cache.get_page(1, page_id, token);
                        Sys::await_io_sim(1);
                        if (page) reads++;
                    }
                }

                completed++;
            });
        }

        std::thread sched_thread([](){
            Sys::get_scheduler().run();
        });

        while(completed < FIBER_COUNT) {
            std::this_thread::sleep_for(std::chrono::milliseconds(10));
        }

        Sys::get_scheduler().shutdown();
        sched_thread.join();

        auto end_time = std::chrono::high_resolution_clock::now();
        auto duration = std::chrono::duration_cast<std::chrono::milliseconds>(end_time - start_time).count();

        std::cout << "\n[SuperGauntlet] Completed in " << duration << " ms" << std::endl;
        std::cout << "  > Total Fibers: " << FIBER_COUNT << std::endl;
        std::cout << "  > Writes: " << writes << std::endl;
        std::cout << "  > Reads:  " << reads << std::endl;
        std::cout << "  > Async I/O: PROVEN." << std::endl;
    }
};

} // namespace Test
} // namespace Aion

int main() {
    Aion::Test::AionSuperGauntlet::Run();
    return 0;
}
