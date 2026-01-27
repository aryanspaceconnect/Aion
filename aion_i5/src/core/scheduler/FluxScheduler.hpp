#pragma once

#include <functional>
#include <deque>
#include <vector>
#include <thread>
#include <mutex>
#include <condition_variable>
#include <atomic>
#include <future>
#include <iostream>
#include <ucontext.h>

namespace Aion {
namespace I5 {
namespace Scheduler {

// Fiber Context
struct Fiber {
    ucontext_t ctx;
    std::function<void()> task;
    bool is_finished = false;
    std::vector<uint8_t> stack;
    int id;
};

/**
 * @brief FluxScheduler
 * A bounded, thread-pool backed fiber scheduler.
 * Fixes: Fake Async (uses real thread pool for IO).
 * Robustness: Max Fiber Cap.
 */
class FluxScheduler {
private:
    static const int MAX_FIBERS = 50000;
    static const int STACK_SIZE = 32 * 1024; // 32KB

    std::deque<Fiber*> run_queue;
    std::mutex queue_mutex;
    ucontext_t main_ctx;
    Fiber* current_fiber = nullptr;

    std::atomic<int> fiber_count{0};

    // Background IO Pool
    std::vector<std::thread> io_threads;
    std::deque<std::function<void()>> io_queue;
    std::mutex io_mutex;
    std::condition_variable io_cv;
    bool running = true;

public:
    FluxScheduler() {
        // Start IO Threads
        for(int i=0; i<4; i++) {
            io_threads.emplace_back(&FluxScheduler::io_worker, this);
        }
    }

    ~FluxScheduler() {
        shutdown();
    }

    void shutdown() {
        {
            std::lock_guard<std::mutex> lock(io_mutex);
            running = false;
        }
        io_cv.notify_all();
        for(auto& t : io_threads) if(t.joinable()) t.join();
    }

    void spawn(std::function<void()> task) {
        if (fiber_count >= MAX_FIBERS) {
            std::cerr << "[Flux] Fiber Cap Reached. Dropping task." << std::endl;
            return;
        }

        Fiber* f = new Fiber();
        f->id = fiber_count++;
        f->task = task;
        f->stack.resize(STACK_SIZE);

        getcontext(&f->ctx);
        f->ctx.uc_stack.ss_sp = f->stack.data();
        f->ctx.uc_stack.ss_size = STACK_SIZE;
        f->ctx.uc_link = &main_ctx;

        makecontext(&f->ctx, (void (*)())&FluxScheduler::trampoline, 1, this);

        std::lock_guard<std::mutex> lock(queue_mutex);
        run_queue.push_back(f);
    }

    void run() {
        while (true) {
            Fiber* next = nullptr;
            {
                std::lock_guard<std::mutex> lock(queue_mutex);
                if (run_queue.empty()) {
                    if (!running && fiber_count == 0) break;
                    // Idle
                } else {
                    next = run_queue.front();
                    run_queue.pop_front();
                }
            }

            if (next) {
                current_fiber = next;
                try {
                    swapcontext(&main_ctx, &next->ctx);
                } catch(...) {
                    std::cerr << "[Flux] Panic caught in scheduler." << std::endl;
                    next->is_finished = true;
                }

                if (next->is_finished) {
                    delete next;
                    fiber_count--;
                } else {
                    // Yielded, put back
                    std::lock_guard<std::mutex> lock(queue_mutex);
                    run_queue.push_back(next);
                }
            } else {
                std::this_thread::sleep_for(std::chrono::microseconds(100));
                if (!running && fiber_count == 0) break;
            }
        }
    }

    void yield() {
        if (current_fiber) {
            swapcontext(&current_fiber->ctx, &main_ctx);
        }
    }

    // True Async I/O: Offload to thread pool and yield
    void async_io(std::function<void()> blocking_task) {
        if (!current_fiber) {
            blocking_task(); // If not in fiber, run sync
            return;
        }

        // We need a flag to know when done.
        // But how do we wake up THIS specific fiber?
        // In this simple model, we yield. The scheduler puts us back in run_queue.
        // We check status. If not done, yield again. (Spin-Yield).
        // Better: Remove from run_queue, add callback to re-enqueue.

        // Simpler Robust Approach for this timeframe:
        // 1. Submit task.
        // 2. Yield until flag set.

        auto ready = std::make_shared<std::atomic<bool>>(false);

        {
            std::lock_guard<std::mutex> lock(io_mutex);
            io_queue.push_back([blocking_task, ready](){
                blocking_task();
                ready->store(true);
            });
        }
        io_cv.notify_one();

        // Wait loop
        while (!ready->load()) {
            yield();
        }
    }

    static void trampoline(FluxScheduler* sched) {
        if (sched->current_fiber) {
            try {
                sched->current_fiber->task();
            } catch (const std::exception& e) {
                std::cerr << "[Flux] Fiber Exception: " << e.what() << std::endl;
            } catch (...) {
                std::cerr << "[Flux] Fiber Unknown Exception" << std::endl;
            }
            sched->current_fiber->is_finished = true;
        }
    }

private:
    void io_worker() {
        while (true) {
            std::function<void()> task;
            {
                std::unique_lock<std::mutex> lock(io_mutex);
                io_cv.wait(lock, [this]{ return !running || !io_queue.empty(); });

                if (!running && io_queue.empty()) return;

                if (!io_queue.empty()) {
                    task = io_queue.front();
                    io_queue.pop_front();
                }
            }
            if (task) task();
        }
    }
};

} // namespace Scheduler
} // namespace I5
} // namespace Aion
