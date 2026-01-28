#pragma once

#include <deque>
#include <vector>
#include <thread>
#include <mutex>
#include <atomic>
#include <functional>
#include <optional>

namespace Aion {
namespace I6 {
namespace Concurrency {

/**
 * @brief WorkStealingScheduler
 * Industrial Concurrency.
 *
 * 1. Decentralized Queues: Each thread has its own deque.
 * 2. Lock-Free Stealing: (Simulated here with spinlocks for simplicity/correctness in C++17 without heavy atomics lib).
 * 3. LIFO for Cache Locality (Hot tasks run first).
 */
class WorkStealingScheduler {
    struct Worker {
        std::deque<std::function<void()>> deque;
        std::mutex mutex; // Per-thread lock (Low contention)
        std::thread thread;
    };

    std::vector<std::unique_ptr<Worker>> workers;
    std::atomic<bool> running{true};
    std::atomic<int> pending_tasks{0};

public:
    WorkStealingScheduler(int count = 4) {
        for (int i = 0; i < count; ++i) {
            workers.push_back(std::make_unique<Worker>());
        }

        for (int i = 0; i < count; ++i) {
            workers[i]->thread = std::thread(&WorkStealingScheduler::worker_loop, this, i);
        }
    }

    ~WorkStealingScheduler() {
        running = false;
        for (auto& w : workers) if(w->thread.joinable()) w->thread.join();
    }

    void submit(std::function<void()> task) {
        // Randomly assign to a worker to spread load
        int id = rand() % workers.size();
        {
            std::lock_guard<std::mutex> lock(workers[id]->mutex);
            workers[id]->deque.push_back(task);
        }
        pending_tasks++;
    }

    void wait_all() {
        while(pending_tasks > 0) {
            std::this_thread::yield();
        }
    }

private:
    void worker_loop(int id) {
        while(running) {
            std::function<void()> task;
            bool found = false;

            // 1. Pop Local (LIFO for cache hotness)
            {
                std::lock_guard<std::mutex> lock(workers[id]->mutex);
                if (!workers[id]->deque.empty()) {
                    task = workers[id]->deque.back();
                    workers[id]->deque.pop_back();
                    found = true;
                }
            }

            // 2. Steal (FIFO for fairness)
            if (!found) {
                for (size_t v = 0; v < workers.size(); ++v) {
                    if (v == id) continue;
                    size_t victim = (id + v) % workers.size(); // Round robin steal

                    if (workers[victim]->mutex.try_lock()) {
                        if (!workers[victim]->deque.empty()) {
                            task = workers[victim]->deque.front(); // Steal oldest
                            workers[victim]->deque.pop_front();
                            found = true;
                        }
                        workers[victim]->mutex.unlock();
                    }
                    if (found) break;
                }
            }

            if (found) {
                try {
                    task();
                } catch (...) {}
                pending_tasks--;
            } else {
                std::this_thread::yield(); // Backoff
            }
        }
    }
};

}
}
}
