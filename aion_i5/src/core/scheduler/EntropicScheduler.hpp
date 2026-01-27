#pragma once

#include <queue>
#include <vector>
#include <functional>
#include <mutex>
#include <iostream>

namespace Aion {
namespace I5 {
namespace Scheduler {

struct EntropicTask {
    std::function<void()> task;
    double entropy; // Priority. Higher = More confusing = More important.

    bool operator<(const EntropicTask& other) const {
        return entropy < other.entropy; // Max heap
    }
};

/**
 * @brief EntropicScheduler
 *
 * INNOVATION:
 * The CPU does not execute tasks in FIFO order.
 * It executes tasks that reduce the system's total confusion (Entropy) first.
 * "A computer that is curious."
 */
class EntropicScheduler {
    std::priority_queue<EntropicTask> queue;
    std::mutex mutex;

public:
    void spawn(std::function<void()> task, double entropy) {
        std::lock_guard<std::mutex> lock(mutex);
        queue.push({task, entropy});
    }

    void run_next() {
        std::function<void()> task;
        {
            std::lock_guard<std::mutex> lock(mutex);
            if (queue.empty()) return;
            task = queue.top().task;
            queue.pop();
        }
        task();
    }

    bool empty() {
        std::lock_guard<std::mutex> lock(mutex);
        return queue.empty();
    }
};

}
}
}
