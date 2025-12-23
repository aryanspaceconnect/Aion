#ifndef AION_ASYNC_H
#define AION_ASYNC_H

#include <coroutine>
#include <exception>
#include <iostream>
#include <thread>
#include <vector>
#include <queue>
#include <mutex>
#include <condition_variable>
#include <functional>
#include <atomic>
#include <optional>

namespace aion {
namespace async {

    // FIRST PRINCIPLES:
    // 1. Suspension points (co_await) save stack state to heap (Coroutine Frame).
    // 2. We need a 'Task' type to handle the return object of a coroutine.
    // 3. We need a 'Scheduler' (Executor) to resume suspended tasks on worker threads.

    // --- Task (The Return Type) ---

    template <typename T>
    struct Task {
        struct promise_type;
        using handle_type = std::coroutine_handle<promise_type>;

        struct promise_type {
            T value;
            std::exception_ptr exception;

            Task get_return_object() {
                return Task(handle_type::from_promise(*this));
            }
            std::suspend_always initial_suspend() { return {}; }
            std::suspend_always final_suspend() noexcept { return {}; }

            void return_value(T v) { value = v; }
            void unhandled_exception() { exception = std::current_exception(); }
        };

        handle_type coro;

        Task(handle_type h) : coro(h) {}
        ~Task() { if (coro) coro.destroy(); }

        // Allow awaiting on a Task (Composition)
        bool await_ready() { return coro.done(); }
        void await_suspend(std::coroutine_handle<> h) {
            // Resume logic for nested coroutines
            // (Simplified: Just resume immediately)
             coro.resume();
        }
        T await_resume() {
            if (coro.promise().exception) std::rethrow_exception(coro.promise().exception);
            return coro.promise().value;
        }
    };

    // Void Specialization
    template <>
    struct Task<void> {
        struct promise_type;
        using handle_type = std::coroutine_handle<promise_type>;

        struct promise_type {
            std::exception_ptr exception;
            Task get_return_object() { return Task(handle_type::from_promise(*this)); }
            std::suspend_always initial_suspend() { return {}; }
            std::suspend_always final_suspend() noexcept { return {}; }
            void return_void() {}
            void unhandled_exception() { exception = std::current_exception(); }
        };

        handle_type coro;
        Task(handle_type h) : coro(h) {}
        ~Task() { if (coro) coro.destroy(); }

        struct Awaiter {
            handle_type coro;
            bool await_ready() { return coro.done(); }
            void await_suspend(std::coroutine_handle<> h) { coro.resume(); } // Sync resume
            void await_resume() { if (coro.promise().exception) std::rethrow_exception(coro.promise().exception); }
        };

        Awaiter operator co_await() { return Awaiter{coro}; }

        void resume() { if (!coro.done()) coro.resume(); }
    };

    // --- The Scheduler (Work Stealing Executor) ---

    class Scheduler {
    private:
        struct WorkItem {
            std::coroutine_handle<> handle;
        };

        std::vector<std::thread> workers_;
        std::queue<WorkItem> global_queue_;
        std::mutex queue_mutex_;
        std::condition_variable cv_;
        std::atomic<bool> running_;

        // Per-thread queue for Work Stealing (Placeholder: global only for now)

    public:
        Scheduler(size_t threads = std::thread::hardware_concurrency()) : running_(true) {
            for (size_t i = 0; i < threads; ++i) {
                workers_.emplace_back([this] { worker_loop(); });
            }
        }

        ~Scheduler() {
            stop();
        }

        void schedule(std::coroutine_handle<> h) {
            {
                std::unique_lock<std::mutex> lock(queue_mutex_);
                global_queue_.push({h});
            }
            cv_.notify_one();
        }

        void stop() {
            running_ = false;
            cv_.notify_all();
            for (auto& t : workers_) {
                if (t.joinable()) t.join();
            }
        }

    private:
        void worker_loop() {
            while (running_) {
                WorkItem item;
                {
                    std::unique_lock<std::mutex> lock(queue_mutex_);
                    cv_.wait(lock, [this] { return !global_queue_.empty() || !running_; });

                    if (!running_ && global_queue_.empty()) return;

                    if (!global_queue_.empty()) {
                        item = global_queue_.front();
                        global_queue_.pop();
                    }
                }

                if (item.handle) {
                    item.handle.resume();
                }
            }
        }
    };

    // Global Scheduler Instance
    // Scheduler& get_scheduler() { static Scheduler s; return s; }

    // --- Awaitables ---

    struct Yield {
        bool await_ready() { return false; }
        void await_suspend(std::coroutine_handle<> h) {
             // Re-schedule self
             // get_scheduler().schedule(h);
        }
        void await_resume() {}
    };

} // namespace async
} // namespace aion

#endif // AION_ASYNC_H
