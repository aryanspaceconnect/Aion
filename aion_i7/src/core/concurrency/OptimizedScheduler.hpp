#pragma once

#include <deque>
#include <vector>
#include <thread>
#include <mutex>
#include <atomic>
#include <functional>
#include <new> // for hardware_destructive_interference_size

namespace Aion {
namespace I7 {
namespace Concurrency {

// Optimization: Prevent False Sharing
// Align each worker to a cache line (64 bytes usually)
struct alignas(64) Worker {
    std::deque<std::function<void()>> deque;
    std::mutex mutex;
    std::thread thread;
    char padding[64]; // Explicit padding if deque/mutex are small
};

class OptimizedScheduler {
    std::vector<Worker*> workers;
    std::atomic<bool> running{true};
    std::atomic<int> pending_tasks{0};

public:
    OptimizedScheduler(int count = 4) {
        for (int i = 0; i < count; ++i) {
            // Allocate aligned
            workers.push_back(new Worker());
        }

        for (int i = 0; i < count; ++i) {
            workers[i]->thread = std::thread(&OptimizedScheduler::worker_loop, this, i);
        }
    }

    ~OptimizedScheduler() {
        running = false;
        for (auto& w : workers) if(w->thread.joinable()) w->thread.join();
        for (auto w : workers) delete w;
    }

    // "Likely" attribute not standard in C++17, but we logic optimize.
    void submit(std::function<void()> task) {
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

            {
                std::lock_guard<std::mutex> lock(workers[id]->mutex);
                if (!workers[id]->deque.empty()) {
                    task = workers[id]->deque.back();
                    workers[id]->deque.pop_back();
                    found = true;
                }
            }

            if (!found) {
                // Steal
                for (size_t v = 0; v < workers.size(); ++v) {
                    if (v == id) continue;
                    size_t victim = (id + v) % workers.size();
                    if (workers[victim]->mutex.try_lock()) {
                        if (!workers[victim]->deque.empty()) {
                            task = workers[victim]->deque.front();
                            workers[victim]->deque.pop_front();
                            found = true;
                        }
                        workers[victim]->mutex.unlock();
                    }
                    if (found) break;
                }
            }

            if (found) {
                try { task(); } catch(...) {}
                pending_tasks--;
            } else {
                std::this_thread::yield();
            }
        }
    }
};

}
}
}
