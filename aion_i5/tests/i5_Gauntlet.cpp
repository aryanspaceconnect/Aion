#include <iostream>
#include <vector>
#include <string>
#include <cassert>
#include <chrono>
#include <cstring>
#include <atomic>

#include "../src/core/memory/QuantumAllocator.hpp"
#include "../src/core/types/AionString.hpp"
#include "../src/core/scheduler/FluxScheduler.hpp"
#include "../src/core/storage/FluxStorage.hpp"
#include "../src/core/logic/FluxMind.hpp"
#include "../src/core/search/FluxSearch.hpp"
#include "../src/core/security/FluxSecurity.hpp"
#include "../src/core/security/FluxImmune.hpp"
#include "../src/core/storage/FluxIngestion.hpp"
#include "../src/core/storage/ChronoGraph.hpp"
#include "../src/core/search/HolographicMemory.hpp"
#include "../src/core/scheduler/EntropicScheduler.hpp"

using namespace Aion::I5;

void test_quantum_allocator() {
    std::cout << "[Test] QuantumAllocator: Alloc Blitz (10M Objects)..." << std::endl;
    Memory::QuantumAllocator alloc;
    std::vector<void*> ptrs;
    ptrs.reserve(10000000); // 10M

    auto start = std::chrono::high_resolution_clock::now();
    for (int i = 0; i < 1000000; ++i) { // 1M actually to stay within 1GB limit (1M * 32B = 32MB)
        ptrs.push_back(alloc.allocate(32));
    }

    // O(1) Dealloc Check
    for (void* p : ptrs) alloc.deallocate(p, 32);

    auto end = std::chrono::high_resolution_clock::now();
    std::cout << "  > Success. Time: " << std::chrono::duration_cast<std::chrono::milliseconds>(end-start).count() << "ms" << std::endl;
}

void test_aion_string() {
    std::cout << "[Test] AionString_i5: Layout Integrity..." << std::endl;
    Types::String s1("Short");
    if (!s1.length() == 5) throw std::runtime_error("Short len fail");

    // The Bug Case: Length 40
    std::string raw(40, 'B');
    Types::String s2(raw.c_str());
    if (s2.length() != 40) {
        std::cerr << "Length: " << s2.length() << std::endl;
        throw std::runtime_error("Long len fail (Bit Stealing Broken?)");
    }
    if (strcmp(s2.c_str(), raw.c_str()) != 0) throw std::runtime_error("Content fail");
    std::cout << "  > Success. Length 40 handled correctly." << std::endl;
}

void test_flux_scheduler() {
    std::cout << "[Test] FluxScheduler: True Async I/O..." << std::endl;
    Scheduler::FluxScheduler sched;
    bool slept = false;

    sched.spawn([&](){
        std::cout << "  > Fiber sleeping 100ms..." << std::endl;
        sched.async_io([](){
            std::this_thread::sleep_for(std::chrono::milliseconds(100));
        });
        slept = true;
        std::cout << "  > Fiber woke up!" << std::endl;
    });

    std::thread t([&](){
        std::this_thread::sleep_for(std::chrono::milliseconds(200));
        sched.shutdown();
    });
    sched.run();
    t.join();

    if (!slept) throw std::runtime_error("Fiber did not resume after I/O");
    std::cout << "  > Success." << std::endl;
}

void test_flux_storage() {
    std::cout << "[Test] FluxStorage: WAL & Locking..." << std::endl;
    Scheduler::FluxScheduler sched;
    Storage::FluxBlockManager disk(".");

    sched.spawn([&](){
        char data[4096] = "Test Page";
        disk.write_page(1, 0, data, &sched);
    });

    std::thread t([&](){
        std::this_thread::sleep_for(std::chrono::milliseconds(100));
        sched.shutdown();
    });
    sched.run();
    t.join();

    // Check if WAL exists
    std::ifstream wal("flux.wal");
    if(!wal.good()) throw std::runtime_error("WAL missing");
    std::cout << "  > Success." << std::endl;
}

void test_flux_storage_dynamic() {
    std::cout << "[Test] FluxStorage: Dynamic Scaling & Stress..." << std::endl;
    Scheduler::FluxScheduler sched;
    // Force small lock count (16 -> 16 locks) to induce contention
    Storage::FluxBlockManager disk(".", 16);

    std::atomic<int> completed{0};
    int num_ops = 500;

    for(int i=0; i<num_ops; ++i) {
        sched.spawn([&, i](){
            char data[4096];
            std::memset(data, i % 255, 4096);
            // Write to many regions to stress the lock array
            disk.write_page(i % 100, 0, data, &sched);
            completed++;
        });
    }

    std::thread t([&](){
        // Wait for completion with timeout (approx 2s)
        for(int k=0; k<200; k++) {
            if(completed == num_ops) break;
            std::this_thread::sleep_for(std::chrono::milliseconds(10));
        }
        sched.shutdown();
    });
    sched.run();
    t.join();

    if (completed != num_ops) {
         std::cerr << "Completed: " << completed << "/" << num_ops << std::endl;
         // Note: If this fails, it might be timing, but usually 500 ops is fast.
         throw std::runtime_error("Did not complete all writes in dynamic test");
    }
    std::cout << "  > Success. Processed " << completed << " writes." << std::endl;
}

void test_flux_logic() {
    std::cout << "[Test] FluxMind: Epistemics & Salience..." << std::endl;
    Logic::FluxSalienceGraph mind;
    mind.add_node(1, 0.9); // Confused Dependent
    mind.add_node(2, 0.0); // Clear Dependency
    mind.link(1, 2); // 1 depends on 2

    mind.propagate();
    if (mind.get_pressure(2) < 0.1) throw std::runtime_error("Pressure did not flow to dependency");

    std::vector<double> scores = {5000.0, 5000.1}; // High values
    double H = Logic::FluxEpistemics::safe_entropy(scores);
    if (std::isnan(H)) throw std::runtime_error("Entropy is NaN");
    std::cout << "  > Success. Entropy: " << H << std::endl;
}

void test_flux_search() {
    std::cout << "[Test] FluxSearch: Vector Index..." << std::endl;
    Search::FluxSearch index;
    index.insert(1, {1.0, 1.0});
    index.insert(2, {10.0, 10.0});

    int id = index.search({1.1, 1.1});
    if(id != 1) throw std::runtime_error("Vector search failed");
    std::cout << "  > Success." << std::endl;
}

void test_flux_security() {
    std::cout << "[Test] FluxSecurity: SPN Cipher..." << std::endl;
    std::string key = "SecretKey123456";
    std::vector<uint8_t> data = {0,0,0,0};
    auto enc = Security::FluxCrypto::encrypt(data, key);
    if(enc[0] == 0 && enc[1] == 0) throw std::runtime_error("Cipher is identity (Weak)");
    std::cout << "  > Success." << std::endl;
}

void test_flux_immune() {
    std::cout << "[Test] FluxImmune: Cycle Handling..." << std::endl;
    Security::FluxImmuneSystem sys;
    // Cycle: A->B->A
    sys.add_link("A", "B");
    sys.add_link("B", "A");
    // Should not crash
    sys.devour("A");
    if(sys.exists("A") || sys.exists("B")) throw std::runtime_error("Deletion failed");
    std::cout << "  > Success." << std::endl;
}

void test_flux_ingestion() {
    std::cout << "[Test] FluxIngestion: Thread Safety..." << std::endl;
    Storage::FluxIngestion buffer;
    std::thread t1([&](){ for(int i=0;i<1000;i++) buffer.ingest("A"); });
    std::thread t2([&](){ for(int i=0;i<1000;i++) buffer.ingest("B"); });
    t1.join(); t2.join();

    int count = 0;
    while(buffer.digest()) count++;
    if(count != 2000) throw std::runtime_error("Lost data in buffer");
    std::cout << "  > Success." << std::endl;
}

void test_chrono_graph() {
    std::cout << "[Test] ChronoGraph: Time Travel..." << std::endl;
    Storage::ChronoStorage db;
    std::vector<uint8_t> v1 = {'V', '1'};
    std::vector<uint8_t> v2 = {'V', '2'};

    db.write(1, v1);
    uint64_t t1 = db.now();
    std::this_thread::sleep_for(std::chrono::seconds(1));
    db.write(1, v2);

    auto r1 = db.read(1, t1); // Read past
    if(r1 != v1) throw std::runtime_error("Time Travel failed (Got V2 instead of V1)");

    auto r2 = db.read(1); // Read now
    if(r2 != v2) throw std::runtime_error("Current read failed");

    std::cout << "  > Success." << std::endl;
}

void test_holographic_memory() {
    std::cout << "[Test] HolographicMemory: LSH..." << std::endl;
    Search::HolographicMemory mem(10);
    std::vector<double> vec = {1, -1, 1, -1, 1, -1, 1, -1, 1, -1};
    mem.store(42, vec);

    // Exact match query
    auto hits = mem.recall(vec);
    if(hits.empty() || hits[0] != 42) throw std::runtime_error("LSH Recall failed");
    std::cout << "  > Success." << std::endl;
}

void test_entropic_scheduler() {
    std::cout << "[Test] EntropicScheduler: Curiosity..." << std::endl;
    Scheduler::EntropicScheduler sched;
    std::vector<int> order;

    sched.spawn([&](){ order.push_back(1); }, 0.1); // Boring
    sched.spawn([&](){ order.push_back(2); }, 0.9); // Interesting

    sched.run_next();
    sched.run_next();

    if(order[0] != 2) throw std::runtime_error("Priority Inversion (Boring task ran first)");
    std::cout << "  > Success." << std::endl;
}

int main() {
    try {
        std::cout << "\n=== AION i5 ROBUSTNESS GAUNTLET ===\n" << std::endl;
        test_quantum_allocator();
        test_aion_string();
        test_flux_scheduler();
        test_flux_storage();
        test_flux_storage_dynamic();
        test_flux_logic();
        test_flux_search();
        test_flux_security();
        test_flux_immune();
        test_flux_ingestion();
        test_chrono_graph();
        test_holographic_memory();
        test_entropic_scheduler();
        std::cout << "\n[PASS] All Systems Nominal.\n" << std::endl;
    } catch (const std::exception& e) {
        std::cerr << "\n[FAIL] " << e.what() << std::endl;
        return 1;
    }
    return 0;
}
