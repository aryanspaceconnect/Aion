#include <ucontext.h>
#include <vector>
#include <deque>
#include <functional>
#include <atomic>
#include <iostream>
#include <thread>
#include <mutex>
#include <condition_variable>

namespace Aion {
namespace Sys {

// The "Axon" is a unit of thought (Fiber)
struct Axon {
    ucontext_t context;
    std::function<void()> task;
    bool is_finished = false;
    bool is_blocked = false; // New state for I/O
    int id;
    std::vector<char> stack;
};

class AxonScheduler {
private:
    std::deque<Axon*> run_queue;
    std::deque<Axon*> io_wait_queue; // Waiting for IO
    ucontext_t main_context;
    Axon* current_axon = nullptr;
    std::atomic<int> axon_id_counter{0};
    std::mutex queue_mutex;
    bool running = true;

    // I/O Simulation Thread
    std::thread io_thread;
    std::mutex io_mutex;
    std::condition_variable io_cv;
    bool io_running = true;

    const size_t STACK_SIZE = 64 * 1024;

public:
    AxonScheduler() {
        io_thread = std::thread(&AxonScheduler::io_poller, this);
    }

    ~AxonScheduler() {
        shutdown();
        if(io_thread.joinable()) io_thread.join();
    }

    void spawn(std::function<void()> task) {
        Axon* axon = new Axon();
        axon->id = axon_id_counter++;
        axon->task = task;
        axon->stack.resize(STACK_SIZE);

        getcontext(&axon->context);
        axon->context.uc_stack.ss_sp = axon->stack.data();
        axon->context.uc_stack.ss_size = STACK_SIZE;
        axon->context.uc_link = &main_context;

        makecontext(&axon->context, (void (*)())&AxonScheduler::trampoline, 1, this);

        std::lock_guard<std::mutex> lock(queue_mutex);
        run_queue.push_back(axon);
    }

    void run() {
        while (running) {
            Axon* next = nullptr;
            {
                std::unique_lock<std::mutex> lock(queue_mutex); // unique_lock for manual unlock
                if (run_queue.empty()) {
                    if (io_wait_queue.empty() && !running) break;

                    lock.unlock(); // Explicit unlock before sleep
                    std::this_thread::yield();
                    continue;
                }
                next = run_queue.front();
                run_queue.pop_front();
            }

            current_axon = next;
            if (!next->is_finished && !next->is_blocked) {
                swapcontext(&main_context, &next->context);
            }

            if (next->is_finished) {
                delete next;
            } else if (next->is_blocked) {
                // Moved to IO queue by await_io
            } else {
                // Yielded but runnable
                std::lock_guard<std::mutex> lock(queue_mutex);
                run_queue.push_back(next);
            }
        }
    }

    // Fiber API: Yield execution
    void yield() {
        if (current_axon) {
            swapcontext(&current_axon->context, &main_context);
        }
    }

    // Fiber API: Block for simulated I/O
    void await_io(int duration_ms) {
        if (!current_axon) return;

        current_axon->is_blocked = true;

        {
            std::lock_guard<std::mutex> lock(io_mutex);
            io_wait_queue.push_back(current_axon);
        }
        io_cv.notify_one();

        // Switch back to scheduler (simulating "Blocking" the fiber but freeing the thread)
        swapcontext(&current_axon->context, &main_context);

        // When we return here, we are unblocked
        current_axon->is_blocked = false;
    }

    static void trampoline(AxonScheduler* sched) {
        if (sched->current_axon) {
            sched->current_axon->task();
            sched->current_axon->is_finished = true;
        }
    }

    void shutdown() {
        running = false;
        io_running = false;
        io_cv.notify_all();
    }

private:
    // Background thread that simulates an async I/O loop
    void io_poller() {
        while (io_running) {
            Axon* ready_axon = nullptr;

            {
                std::unique_lock<std::mutex> lock(io_mutex);
                io_cv.wait(lock, [this]{ return !io_wait_queue.empty() || !io_running; });

                if (!io_running) break;

                if (!io_wait_queue.empty()) {
                    ready_axon = io_wait_queue.front();
                    io_wait_queue.pop_front();
                }
            }

            if (ready_axon) {
                // Simulate Disk Latency
                std::this_thread::sleep_for(std::chrono::microseconds(50));

                // Wake up the fiber
                std::lock_guard<std::mutex> lock(queue_mutex);
                ready_axon->is_blocked = false;
                run_queue.push_back(ready_axon);
            }
        }
    }
};

AxonScheduler& get_scheduler() {
    static AxonScheduler sched;
    return sched;
}

void spawn_thought(std::function<void()> f) {
    get_scheduler().spawn(f);
}

void yield_thought() {
    get_scheduler().yield();
}

void await_io_sim(int ms) {
    get_scheduler().await_io(ms);
}

} // namespace Sys
} // namespace Aion
