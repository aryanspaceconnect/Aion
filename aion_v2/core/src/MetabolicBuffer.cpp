#include <vector>
#include <string>
#include <atomic>
#include <thread>
#include <mutex>
#include <condition_variable>
#include <iostream>

namespace Aion {
namespace Core {

// The raw nutrient
struct Nutrient {
    std::string data;
    std::string type;
    int priority;
};

// A Lock-Free(ish) Ring Buffer
class MetabolicBuffer {
private:
    static const size_t SIZE = 1024;
    Nutrient buffer[SIZE];
    std::atomic<size_t> head{0};
    std::atomic<size_t> tail{0};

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

    bool ingest(const std::string& data, const std::string& type) {
        size_t current_tail = tail.load(std::memory_order_relaxed);
        size_t next_tail = (current_tail + 1) % SIZE;

        if (next_tail == head.load(std::memory_order_acquire)) {
            // Buffer full (Indigestion)
            return false;
        }

        buffer[current_tail] = {data, type, 1};
        tail.store(next_tail, std::memory_order_release);

        digest_trigger.notify_one();
        return true;
    }

private:
    void digest_loop() {
        while (running) {
            std::unique_lock<std::mutex> lock(enzyme_mutex);
            digest_trigger.wait(lock, [this]{ return !running || head.load() != tail.load(); });

            if (!running) break;

            // Batch process until empty
            while (head.load() != tail.load()) {
                size_t current_head = head.load(std::memory_order_relaxed);
                Nutrient& n = buffer[current_head];

                // ENZYMATIC ACTION: Compress/Clean
                std::string processed = "DIGESTED[" + n.data + "]";

                // In a real system, this pushes to the RegionManager
                // std::cout << "[MetabolicBuffer] Absorbed: " << processed << std::endl;

                head.store((current_head + 1) % SIZE, std::memory_order_release);
            }
        }
    }
};

} // namespace Core
} // namespace Aion
