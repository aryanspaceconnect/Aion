#ifndef AION_FEEDBACK_LOOP_H
#define AION_FEEDBACK_LOOP_H

#include "SalienceGraph.h"
#include <mutex>

namespace aion {
namespace attention {

    /**
     * @brief The Feedback Loop.
     *
     * FIRST PRINCIPLES:
     * 1. Reinforcement Learning: The system learns what actions yield Information Gain.
     * 2. Frustration: Repeated failures on a node should lower its salience (Boredom).
     * 3. Surprise: Unexpected high entropy reduction boosts salience.
     */

    enum class OutcomeType {
        SUCCESS_NEW_INFO,   // Found new nodes/facts
        SUCCESS_VERIFIED,   // Confirmed existing belief (Entropy reduced)
        FAILURE_TIMEOUT,    // Network error
        FAILURE_USELESS,    // No new info
        FAILURE_BLOCKED     // Robot trap / 403
    };

    struct ActionResult {
        ActionTask task;
        OutcomeType outcome;
        double entropy_reduction; // How much did we learn?
    };

    class FeedbackLoop {
    private:
        SalienceGraph& graph_;

        // Frustration Map (NodeID -> FailureCount)
        std::unordered_map<NodeID, int> failures_;
        std::mutex mutex_;

    public:
        FeedbackLoop(SalienceGraph& graph) : graph_(graph) {}

        void process_feedback(const ActionResult& result) {
            std::unique_lock<std::mutex> lock(mutex_);

            // Adjust Node Weights based on outcome
            // Note: SalienceGraph needs an API for external adjustment.
            // Assuming we can modify `self_pressure`.

            // We can't modify graph directly here easily without exposing internals.
            // Better pattern: FeedbackLoop produces "Signal Adjustments" consumed by Engine.
            // For Prototype: Direct manipulation simulation.

            switch (result.outcome) {
                case OutcomeType::SUCCESS_NEW_INFO:
                    // Reward: Boost neighbors?
                    // Actually, if we found info, entropy drops. Salience drops naturally.
                    // But we might want to crawl neighbors.
                    failures_[result.task.target] = 0;
                    break;

                case OutcomeType::SUCCESS_VERIFIED:
                    failures_[result.task.target] = 0;
                    break;

                case OutcomeType::FAILURE_TIMEOUT:
                case OutcomeType::FAILURE_BLOCKED:
                    failures_[result.task.target]++;
                    // Exponential backoff via Salience Penalty
                    // graph_.penalize(result.task.target, failures_[result.task.target]);
                    break;

                case OutcomeType::FAILURE_USELESS:
                    // Boredom. Stop looking here.
                    // graph_.suppress(result.task.target);
                    break;
            }
        }
    };

}
}

#endif // AION_FEEDBACK_LOOP_H
