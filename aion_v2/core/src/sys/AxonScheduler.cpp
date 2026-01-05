#include <ucontext.h>
#include <vector>
#include <deque>
#include <functional>
#include <atomic>
#include <iostream>
#include <thread>
#include <mutex>

namespace Aion {
namespace Sys {

// The "Axon" is a unit of thought (Fiber)
struct Axon {
    ucontext_t context;
    std::function<void()> task;
    bool is_finished = false;
    int id;
    // Stack for the context
    std::vector<char> stack;
};

class AxonScheduler {
private:
    std::deque<Axon*> run_queue;
    ucontext_t main_context;
    Axon* current_axon = nullptr;
    std::atomic<int> axon_id_counter{0};
    std::mutex queue_mutex;
    bool running = true;

    // Fixed stack size per Axon (64KB) - Tuning for density
    const size_t STACK_SIZE = 64 * 1024;

public:
    AxonScheduler() = default;

    // Spawn a new thought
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

    // The event loop
    void run() {
        while (true) {
            Axon* next = nullptr;
            {
                std::lock_guard<std::mutex> lock(queue_mutex);
                if (run_queue.empty()) {
                    if (!running) break;
                    // Idle sleep could go here
                    continue;
                }
                next = run_queue.front();
                run_queue.pop_front();
            }

            current_axon = next;
            if (!next->is_finished) {
                swapcontext(&main_context, &next->context);
            }

            // Cleanup if finished
            if (next->is_finished) {
                delete next;
            } else {
                // Re-queue if yielded
                std::lock_guard<std::mutex> lock(queue_mutex);
                run_queue.push_back(next);
            }
        }
    }

    // Cooperative yield
    void yield() {
        if (current_axon) {
            swapcontext(&current_axon->context, &main_context);
        }
    }

    // Helper to start the task
    static void trampoline(AxonScheduler* sched) {
        if (sched->current_axon) {
            sched->current_axon->task();
            sched->current_axon->is_finished = true;
        }
    }

    void shutdown() {
        running = false;
    }
};

// Global scheduler instance for easy access
AxonScheduler& get_scheduler() {
    static AxonScheduler sched;
    return sched;
}

// API for users
void spawn_thought(std::function<void()> f) {
    get_scheduler().spawn(f);
}

void yield_thought() {
    get_scheduler().yield();
}

} // namespace Sys
} // namespace Aion
