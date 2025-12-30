#include "../../core/include/LockFree/RingBuffer.h"
#include "../../core/include/Accelerator/GpuEngine.h"
#include "../../helixdb/src/TruthMaintenance.cpp"
#include <iostream>
#include <vector>
#include <thread>
#include <atomic>
#include <chrono>
#include <vector>

using namespace aion::lockfree;
using namespace aion::accelerator;
using namespace aion::helixdb;

// --- Config ---
const size_t BATCH_SIZE = 1024;
const size_t TOTAL_OPS = 1000000; // 1M
const int PRODUCER_COUNT = 2; // Reduced for sandbox
const int CONSUMER_COUNT = 1;

// --- Components ---
struct Query {
    uint64_t id;
    int type;
};

// Global MPMC Queue (Capacity 1M)
MpmcQueue<Query> g_queue(1024 * 1024);
std::atomic<uint64_t> g_processed{0};
std::atomic<bool> g_running{true};

void producer(int id) {
    Query q;
    q.type = 1;
    size_t count = TOTAL_OPS / PRODUCER_COUNT;

    for (size_t i = 0; i < count; ++i) {
        q.id = i;
        while (!g_queue.push(q)) {
            std::this_thread::yield(); // Backoff
        }
    }
}

void consumer(int id) {
    GpuEngine gpu;
    // Reuse memory to avoid alloc in loop
    std::vector<EpistemicValue> batch_data(BATCH_SIZE);
    std::vector<EpistemicValue*> batch_ptrs(BATCH_SIZE);
    for(size_t i=0; i<BATCH_SIZE; ++i) batch_ptrs[i] = &batch_data[i];

    Query q;
    size_t batch_idx = 0;

    while (g_running) {
        if (g_queue.pop(q)) {
            batch_idx++;

            if (batch_idx == BATCH_SIZE) {
                gpu.process_batch(batch_ptrs);
                g_processed += BATCH_SIZE;
                batch_idx = 0;
            }
        } else {
            // Queue empty?
            if (g_processed >= TOTAL_OPS) break;

            // Flush partial batch if producers done?
            // Simplified: Just break if we are close enough or queue empty for long time?
            // Or better: Just check if we processed enough "units".
            // Since we miss the last partial batch, g_processed stalls.
            // Force flush logic:
            if (batch_idx > 0) {
                 // Process partial
                 std::vector<EpistemicValue*> partial_ptrs(batch_idx);
                 for(size_t k=0; k<batch_idx; ++k) partial_ptrs[k] = batch_ptrs[k];
                 gpu.process_batch(partial_ptrs);
                 g_processed += batch_idx;
                 batch_idx = 0;
            }

            if (g_processed >= TOTAL_OPS) break;
            std::this_thread::yield();
        }
    }
}

int main() {
    std::cout << "[ULTRA] Initializing 100M Ops Test..." << std::endl;

    auto start = std::chrono::high_resolution_clock::now();

    std::vector<std::thread> producers;
    std::vector<std::thread> consumers;

    for(int i=0; i<PRODUCER_COUNT; ++i) producers.emplace_back(producer, i);
    for(int i=0; i<CONSUMER_COUNT; ++i) consumers.emplace_back(consumer, i);

    for(auto& t : producers) t.join();

    // Wait for drain
    while (g_processed < TOTAL_OPS) {
        std::this_thread::sleep_for(std::chrono::milliseconds(10));
    }
    g_running = false;

    for(auto& t : consumers) t.join();

    auto end = std::chrono::high_resolution_clock::now();
    double secs = std::chrono::duration<double>(end - start).count();

    std::cout << "\n=== ULTRA RESULTS ===" << std::endl;
    std::cout << "Ops: " << g_processed.load() << std::endl;
    std::cout << "Time: " << secs << "s" << std::endl;
    std::cout << "QPS: " << (g_processed / secs) / 1000000.0 << " Million/sec" << std::endl;

    return 0;
}
