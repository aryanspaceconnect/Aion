#include "../../aletheia/include/PageManager.h"
#include "../../aletheia/include/SlottedPage.h"
#include "../../aletheia/include/WAL.h"
#include "../../aletheia/include/Transaction.h"
#include "../../aletheia/src/TruthMaintenance.cpp"
#include <iostream>
#include <vector>
#include <thread>
#include <atomic>
#include <random>
#include <chrono>
#include <mutex>
#include <sstream>

using namespace aion::aletheia;
using namespace aion::storage;

// --- Global Stats ---
std::atomic<uint64_t> g_txns_committed{0};
std::atomic<uint64_t> g_read_ops{0};
std::atomic<uint64_t> g_conflicts{0};
std::atomic<bool> g_running{true};

// --- Simulation Components ---

class Universe {
public:
    PageManager pm;
    WAL wal;
    TransactionManager tm;
    TruthMaintenanceSystem tms;

    // In-Memory Index for prototype speed (Simulating AletheiaIndex)
    std::vector<EpistemicValue> facts;
    std::mutex facts_mutex;

    Universe() : pm("universe.db", 5000), wal("universe.wal"), tm(wal) {
        // Pre-allocate slots for facts
        facts.resize(10000);
    }
};

void crawler_agent(Universe& u, int id) {
    std::mt19937 rng(id);
    std::uniform_int_distribution<int> dist_fact(0, 9999);
    std::uniform_int_distribution<int> dist_src(1, 100);
    std::uniform_real_distribution<float> dist_conf(0.1, 0.99);

    while (g_running) {
        // 1. Discover Fact
        int fact_id = dist_fact(rng);
        uint32_t src_id = dist_src(rng);
        float conf = dist_conf(rng);
        std::string val = (rng() % 2 == 0) ? "True" : "False"; // Binary truth for simplicity

        // 2. Write to DB (Transactional)
        auto* txn = u.tm.begin();

        // Ingest into Epistemic Store (Simulated via In-Mem Vector backed by WAL)
        {
            std::unique_lock<std::mutex> lock(u.facts_mutex);
            u.facts[fact_id].add_observation(val, conf, src_id);
        }

        u.tm.commit(txn);
        g_txns_committed++;

        // Yield to allow others
        // std::this_thread::yield();
    }
}

void reasoner_agent(Universe& u) {
    while (g_running) {
        // Scan random facts and update belief
        // In real system: Driven by Dirty List

        int batch_size = 100;
        {
            std::unique_lock<std::mutex> lock(u.facts_mutex);
            for(int i=0; i<batch_size; ++i) {
                int id = rand() % 10000;
                u.tms.update_belief(u.facts[id]);
            }
        }

        std::this_thread::sleep_for(std::chrono::milliseconds(10));
    }
}

void chaos_agent(Universe& u) {
    while (g_running) {
        std::this_thread::sleep_for(std::chrono::seconds(1));

        // Crash a random source reliability
        uint32_t target = (rand() % 100) + 1;
        // u.tms.register_source(target, 0.01f); // Public API needed to update?
        // For simulation, we assume TMS exposes a way or we re-register.
        u.tms.register_source(target, 0.01f);

        // std::cout << "[Chaos] Source " << target << " discredited." << std::endl;
    }
}

int main() {
    std::cout << "[SimUniverse] Initializing..." << std::endl;

    // Cleanup
    system("rm -f universe.db universe.wal");

    Universe u;

    // Register Sources
    for(int i=1; i<=100; ++i) {
        u.tms.register_source(i, 0.8f); // Default High Trust
    }

    // Launch Agents
    std::vector<std::thread> threads;

    // 20 Crawlers
    for(int i=0; i<20; ++i) threads.emplace_back(crawler_agent, std::ref(u), i);

    // 5 Reasoners
    for(int i=0; i<5; ++i) threads.emplace_back(reasoner_agent, std::ref(u));

    // 1 Chaos Monkey
    threads.emplace_back(chaos_agent, std::ref(u));

    // Monitor
    auto start = std::chrono::high_resolution_clock::now();

    while (true) {
        std::this_thread::sleep_for(std::chrono::seconds(1));
        auto now = std::chrono::high_resolution_clock::now();
        double elapsed = std::chrono::duration<double>(now - start).count();

        uint64_t txns = g_txns_committed.load();

        std::cout << "[Stats] T=" << (int)elapsed << "s | Txns: " << txns
                  << " (" << (uint64_t)(txns/elapsed) << "/s) | Pool: "
                  << u.pm.totalPages() << " pages" << std::endl;

        if (txns > 500000 || elapsed > 30) {
            g_running = false;
            break;
        }
    }

    for(auto& t : threads) t.join();

    std::cout << "[SimUniverse] Complete." << std::endl;
    return 0;
}
