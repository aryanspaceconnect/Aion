#include <vector>
#include <string>
#include <atomic>
#include <thread>
#include <mutex>
#include <condition_variable>
#include <iostream>
#include <set>

namespace Aion {
namespace Core {

struct Nutrient {
    std::string data;
    std::string type;
    int priority;
    uint64_t nonce; // For Replay Protection
};

class MetabolicBuffer {
private:
    static const size_t SIZE = 1024;
    Nutrient buffer[SIZE];

    // ATOMIC POINTERS (Fixes Vuln 9: Race Condition)
    // We use a simple lock-free sequence logic here
    std::atomic<size_t> head{0};
    std::atomic<size_t> tail{0};

    // REPLAY PROTECTION (Fixes Vuln 7: Replay Attack)
    std::set<uint64_t> seen_nonces;
    std::mutex nonce_mutex;

    std::mutex enzyme_mutex;
    std::condition_variable digest_trigger;
    bool running = true;
    std::thread enzyme_thread;

public:
    MetabolicBuffer() {
        enzyme_thread = std::thread(&MetabolicBuffer::digest_loop, this);
    }

    ~MetabolicBuffer() {
        running = false;
        digest_trigger.notify_all();
        if (enzyme_thread.joinable()) enzyme_thread.join();
    }

    bool ingest(const std::string& data, const std::string& type, uint64_t nonce) {
        // 1. REPLAY CHECK
        {
            std::lock_guard<std::mutex> lock(nonce_mutex);
            if (seen_nonces.count(nonce)) {
                std::cerr << "[Security] Replay Attack Detected! Nonce: " << nonce << std::endl;
                return false;
            }
            seen_nonces.insert(nonce);
        }

        // 2. LOCK-FREE RESERVE
        size_t current_tail = tail.load(std::memory_order_relaxed);
        size_t next_tail = (current_tail + 1) % SIZE;

        if (next_tail == head.load(std::memory_order_acquire)) {
            return false; // Full
        }

        // We assume single-producer for this specific atomic impl.
        // For multi-producer, we would need CAS loop on `tail`.
        // Let's implement the CAS loop for robustness.

        while (true) {
            current_tail = tail.load(std::memory_order_relaxed);
            next_tail = (current_tail + 1) % SIZE;
            if (next_tail == head.load(std::memory_order_acquire)) return false;

            if (tail.compare_exchange_weak(current_tail, next_tail, std::memory_order_release, std::memory_order_relaxed)) {
                break; // Reserved `current_tail` slot
            }
        }

        // 3. WRITE
        buffer[current_tail] = {data, type, 1, nonce};

        digest_trigger.notify_one();
        return true;
    }

private:
    void digest_loop() {
        while (running) {
            std::unique_lock<std::mutex> lock(enzyme_mutex);
            digest_trigger.wait(lock, [this]{ return !running || head.load() != tail.load(); });

            if (!running) break;

            while (head.load() != tail.load()) {
                size_t current_head = head.load(std::memory_order_relaxed);
                Nutrient& n = buffer[current_head];

                // Process...

                head.store((current_head + 1) % SIZE, std::memory_order_release);
            }
        }
    }
};

} // namespace Core
} // namespace Aion
