#include "../../helixdb/include/PageManager.h"
#include "../../helixdb/src/TruthMaintenance.cpp"
#include <iostream>
#include <vector>
#include <thread>
#include <atomic>
#include <chrono>
#include <mutex>
#include <algorithm>
#include <cmath>

using namespace aion::helixdb;
using namespace aion::storage;

// --- Config ---
const int THREAD_COUNT = 1000; // The Breaker
const size_t OPS_PER_THREAD = 10000;
const size_t TOTAL_OPS = THREAD_COUNT * OPS_PER_THREAD;

// --- Shared State ---
std::atomic<uint64_t> completed_ops{0};
std::vector<double> latencies_ms; // Not thread safe, will use aggregation
std::mutex lat_mutex;

class MaxUniverse {
public:
    // We use the "Old" PageManager with Mutexes to prove it fails
    PageManager pm;
    TruthMaintenanceSystem tms;
    std::vector<EpistemicValue> facts;
    std::vector<std::mutex> fact_locks;

    MaxUniverse() : pm("max_stress.db", 10000) {
        facts.resize(100000);
        fact_locks = std::vector<std::mutex>(1024);
    }
};

void worker_thread(MaxUniverse& u, int id) {
    std::vector<double> local_lats;
    local_lats.reserve(OPS_PER_THREAD);

    for(size_t i=0; i<OPS_PER_THREAD; ++i) {
        auto start = std::chrono::high_resolution_clock::now();

        // Simulate a Transaction
        uint64_t fact_id = (id * OPS_PER_THREAD + i) % 100000;

        // 1. Lock Contention Point
        uint64_t lock_idx = fact_id % 1024;
        u.fact_locks[lock_idx].lock();

        // 2. Logic
        u.facts[fact_id].add_observation("True", 0.5, 1);
        u.tms.update_belief(u.facts[fact_id]);

        // 3. IO Contention Point (Simulated Page Access)
        // Accessing random page to force mutex contention in PageManager
        PageID pid = fact_id % 10000;
        Frame& f = u.pm.fetchPage(pid);
        u.pm.unpinPage(pid, false);

        u.fact_locks[lock_idx].unlock();

        auto end = std::chrono::high_resolution_clock::now();
        local_lats.push_back(std::chrono::duration<double, std::milli>(end - start).count());
        completed_ops++;
    }

    // Merge stats
    std::lock_guard<std::mutex> l(lat_mutex);
    latencies_ms.insert(latencies_ms.end(), local_lats.begin(), local_lats.end());
}

int main() {
    std::cout << "[MAX STRESS] Initializing 1000 Threads..." << std::endl;
    system("rm -f max_stress.db");

    MaxUniverse u;

    // Allocate pages first to avoid "allocation" contention masking "access" contention
    for(int i=0; i<10000; ++i) u.pm.allocatePage();

    auto start = std::chrono::high_resolution_clock::now();

    std::vector<std::thread> threads;
    for(int i=0; i<THREAD_COUNT; ++i) {
        threads.emplace_back(worker_thread, std::ref(u), i);
    }

    for(auto& t : threads) t.join();

    auto end = std::chrono::high_resolution_clock::now();
    double total_time_ms = std::chrono::duration<double, std::milli>(end - start).count();

    // --- Analysis ---
    std::sort(latencies_ms.begin(), latencies_ms.end());
    size_t n = latencies_ms.size();
    double p50 = latencies_ms[n * 0.50];
    double p95 = latencies_ms[n * 0.95];
    double p99 = latencies_ms[n * 0.99];
    double max_lat = latencies_ms[n - 1];

    std::cout << "\n=== FAILURE ANALYSIS DATA ===" << std::endl;
    std::cout << "Threads: " << THREAD_COUNT << std::endl;
    std::cout << "Throughput: " << (TOTAL_OPS / (total_time_ms / 1000.0)) << " Ops/Sec" << std::endl;
    std::cout << "Latency P50: " << p50 << " ms" << std::endl;
    std::cout << "Latency P99: " << p99 << " ms" << std::endl;
    std::cout << "Latency Max: " << max_lat << " ms" << std::endl;

    if (p99 > 5.0) {
        std::cout << "VERDICT: FAILED (P99 > 5ms)" << std::endl;
        std::cout << "CAUSE: Context Switching & Lock Contention" << std::endl;
    } else {
        std::cout << "VERDICT: PASSED (Surprisingly)" << std::endl;
    }

    return 0;
}
