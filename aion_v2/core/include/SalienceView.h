#ifndef AION_SALIENCE_VIEW_H
#define AION_SALIENCE_VIEW_H

#include "ActionPlanner.h"
#include <mutex>
#include <vector>
#include <queue>

namespace aion {
namespace attention {

    /**
     * @brief Materialized View for Action Tasks.
     *
     * FIRST PRINCIPLES:
     * 1. Decoupling: The Planner runs at 1Hz. The Workers run at 1kHz.
     * 2. The View acts as a Buffer / Queue.
     * 3. Persistence: Must survive crashes so we don't lose "Focus".
     */

    class SalienceView {
    private:
        struct TaskEntry {
            ActionTask task;
            bool operator<(const TaskEntry& other) const {
                return task.priority < other.task.priority; // Max Heap
            }
        };

        std::priority_queue<TaskEntry> queue_;
        std::mutex mutex_;

    public:
        void refresh(const std::vector<ActionTask>& tasks) {
            std::unique_lock<std::mutex> lock(mutex_);
            // Replace queue? Or Merge?
            // Merge is better but hard with std::priority_queue.
            // For prototype: Replace.
            // Real impl: Use a persistent heap on disk (Aletheia).

            // Clear
            queue_ = std::priority_queue<TaskEntry>();

            for (const auto& t : tasks) {
                queue_.push({t});
            }
        }

        // Worker API
        bool pop_task(ActionTask& out_task) {
            std::unique_lock<std::mutex> lock(mutex_);
            if (queue_.empty()) return false;

            out_task = queue_.top().task;
            queue_.pop();
            return true;
        }

        size_t size() {
            std::unique_lock<std::mutex> lock(mutex_);
            return queue_.size();
        }
    };

}
}

#endif // AION_SALIENCE_VIEW_H
