#include "../../aletheia/include/PageManager.h"
#include "../../aletheia/include/SlottedPage.h"
#include "../../aletheia/include/WAL.h"
#include "../../aletheia/src/TruthMaintenance.cpp"
#include <iostream>
#include <vector>
#include <thread>
#include <atomic>
#include <chrono>
#include <random>
#include <cassert>
#include <mutex>
#include <algorithm>

using namespace aion::aletheia;
using namespace aion::storage;

// --- Utils ---
class StopWatch {
    using Clock = std::chrono::high_resolution_clock;
    Clock::time_point start_;
public:
    StopWatch() : start_(Clock::now()) {}
    double elapsed_ms() {
        return std::chrono::duration<double, std::milli>(Clock::now() - start_).count();
    }
};

// --- Test 1: Buffer Pool Thrashing ---
// Scenario: Pool Size = 10 pages. Dataset = 1000 pages.
// Access Pattern: Random Zipfian (Some pages hot, mostly cold).
void stress_buffer_pool_thrashing() {
    std::cout << "\n[STRESS] Buffer Pool Thrashing (100x Oversubscription)..." << std::endl;

    std::string db_file = "stress_thrash.db";
    system(("rm -f " + db_file).c_str());

    // Tiny Pool: 50 Pages (200KB)
    PageManager pm(db_file, 50);

    // 1. Fill DB with 5000 Pages
    std::cout << "  -> Creating 5000 pages..." << std::endl;
    for (int i = 0; i < 5000; ++i) {
        PageID pid = pm.allocatePage();
        Frame& f = pm.fetchPage(pid);
        SlottedPage::init(f.data, pid);
        pm.unpinPage(pid, true); // Dirty write
    }
    pm.flushAll(); // Ensure on disk

    // 2. Random Access Loop
    std::cout << "  -> Reading random pages..." << std::endl;
    std::mt19937 rng(42);
    std::uniform_int_distribution<int> dist(0, 4999);

    StopWatch sw;
    int ops = 10000;
    for (int i = 0; i < ops; ++i) {
        PageID pid = dist(rng);
        Frame& f = pm.fetchPage(pid);

        // Verify PageID (Sanity Check for corruption)
        auto* header = reinterpret_cast<PageHeader*>(f.data);
        if (header->page_id != pid) {
            std::cerr << "FATAL: PageID Mismatch! Expected " << pid << " got " << header->page_id << std::endl;
            exit(1);
        }

        pm.unpinPage(pid, false);
    }

    double ms = sw.elapsed_ms();
    std::cout << "  -> " << ops << " reads in " << ms << "ms (" << (ops/ms)*1000 << " IOPS)" << std::endl;
    // Expected: Low IOPS due to eviction

    system(("rm -f " + db_file).c_str());
}

// --- Test 2: Concurrency & Lock Contention ---
// Scenario: 10 Threads fighting to allocate pages.
void stress_concurrency_page_alloc() {
    std::cout << "\n[STRESS] Concurrent Page Allocation (Lock Contention)..." << std::endl;

    std::string db_file = "stress_mutex.db";
    system(("rm -f " + db_file).c_str());

    PageManager pm(db_file, 1000);

    int thread_count = 16; // High contention
    int pages_per_thread = 1000;
    std::vector<std::thread> threads;
    std::atomic<int> errors{0};

    StopWatch sw;

    for (int t = 0; t < thread_count; ++t) {
        threads.emplace_back([&, t]() {
            for (int i = 0; i < pages_per_thread; ++i) {
                try {
                    PageID pid = pm.allocatePage();
                    Frame& f = pm.fetchPage(pid);
                    SlottedPage::init(f.data, pid);

                    // Simulate work
                    std::this_thread::sleep_for(std::chrono::microseconds(1));

                    pm.unpinPage(pid, true);
                } catch (...) {
                    errors++;
                }
            }
        });
    }

    for (auto& t : threads) t.join();

    double ms = sw.elapsed_ms();
    std::cout << "  -> Allocated " << (thread_count * pages_per_thread) << " pages in " << ms << "ms" << std::endl;
    std::cout << "  -> Errors: " << errors.load() << std::endl;

    // Check total pages
    assert(pm.totalPages() == (uint32_t)(thread_count * pages_per_thread));

    system(("rm -f " + db_file).c_str());
}

// --- Test 3: Epistemic Convergence ---
// Scenario: A controversial fact gets 100,000 updates.
// Checks if score drifts to infinity or NaN.
void stress_epistemic_convergence() {
    std::cout << "\n[STRESS] Epistemic Numerical Stability..." << std::endl;

    TruthMaintenanceSystem tms;
    uint32_t SRC_A = 1;
    tms.register_source(SRC_A, 0.51f); // Slightly credible

    EpistemicValue val;
    std::string truth = "Truth";

    StopWatch sw;
    int ops = 100000;

    for (int i = 0; i < ops; ++i) {
        val.add_observation(truth, 0.1f, SRC_A); // Small evidence
    }

    tms.update_belief(val); // Batch update? No, our impl iterates.

    double ms = sw.elapsed_ms();

    float final_score = val.candidates[0].score;
    std::cout << "  -> Processed " << ops << " observations in " << ms << "ms" << std::endl;
    std::cout << "  -> Final Score: " << final_score << std::endl;

    // Log Odds should grow linearly if evidence is independent?
    // 0.1 * 100000 = 10000.
    // If it's NaN or Inf, we failed.
    if (std::isinf(final_score) || std::isnan(final_score)) {
        std::cerr << "FAIL: Score Diverged!" << std::endl;
    } else {
        std::cout << "  [PASS] Score is finite." << std::endl;
    }
}

// --- Test 4: WAL Throughput ---
// Sequential writes.
void stress_wal_throughput() {
    std::cout << "\n[STRESS] WAL Throughput (Group Commit)..." << std::endl;

    std::string wal_file = "stress.wal";
    system(("rm -f " + wal_file).c_str());

    WAL wal(wal_file);
    std::vector<uint8_t> payload(100, 'X'); // 100 bytes

    StopWatch sw;
    int txns = 50000;

    for (int i = 0; i < txns; ++i) {
        wal.log_insert(i, 1, 1, payload);
        if (i % 10 == 0) wal.log_commit(i); // Commit every 10
    }

    double ms = sw.elapsed_ms();
    size_t total_bytes = txns * 100;
    double mb_s = (total_bytes / 1024.0 / 1024.0) / (ms / 1000.0);

    std::cout << "  -> Logged " << txns << " records (" << total_bytes/1024 << " KB) in " << ms << "ms" << std::endl;
    std::cout << "  -> Throughput: " << mb_s << " MB/s" << std::endl;

    system(("rm -f " + wal_file).c_str());
}

int main() {
    try {
        stress_buffer_pool_thrashing();
        stress_concurrency_page_alloc();
        stress_epistemic_convergence();
        stress_wal_throughput();
        std::cout << "\n[ALL STRESS TESTS COMPLETED]" << std::endl;
    } catch (const std::exception& e) {
        std::cerr << "CRITICAL FAILURE: " << e.what() << std::endl;
        return 1;
    }
    return 0;
}
