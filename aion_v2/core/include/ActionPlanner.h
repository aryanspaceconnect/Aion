#ifndef AION_ACTION_PLANNER_H
#define AION_ACTION_PLANNER_H

#include "SalienceGraph.h"
#include <vector>
#include <string>
#include <iostream>

namespace aion {
namespace attention {

    /**
     * @brief The Action Planner.
     *
     * FIRST PRINCIPLES:
     * 1. Attention is potential energy. Action is kinetic energy.
     * 2. Thresholds: We don't act on everything. We need hysteresis to avoid jitter.
     * 3. Backoff: If an action fails, we reduce the salience of the node locally (frustration).
     */

    enum class ActionType {
        CRAWL_SOURCE,       // Go fetch new data
        VERIFY_FACT,        // Run cross-check logic
        COMPUTE_DERIVATION, // Run transform
        PRUNE_HISTORY,      // Garbage collect
        USER_QUERY          // Ask the human
    };

    struct ActionTask {
        ActionType type;
        NodeID target;
        double priority;
        std::string reasoning;
    };

    class ActionPlanner {
    private:
        // Config
        double crawl_threshold_ = 0.5;
        double verify_threshold_ = 0.8;
        double user_threshold_ = 0.95; // Only bother user for critical confusion

    public:
        std::vector<ActionTask> plan(const std::vector<SalienceNode>& high_salience_nodes) {
            std::vector<ActionTask> tasks;

            for (const auto& node : high_salience_nodes) {
                // Heuristic Decision Tree
                // (In v4, this becomes a Reinforcement Learning Policy)

                if (node.type == NodeType::SOURCE) {
                    if (node.total_salience > crawl_threshold_) {
                        tasks.push_back({
                            ActionType::CRAWL_SOURCE,
                            node.id,
                            node.total_salience,
                            "High source importance + entropy"
                        });
                    }
                }
                else if (node.type == NodeType::ARTIFACT) {
                    if (node.entropy > 0.9) {
                        // Extreme confusion
                        if (node.total_salience > user_threshold_) {
                            tasks.push_back({
                                ActionType::USER_QUERY,
                                node.id,
                                node.total_salience,
                                "Critical Confusion requires human arbitration"
                            });
                        } else {
                            tasks.push_back({
                                ActionType::VERIFY_FACT,
                                node.id,
                                node.total_salience,
                                "High Entropy requires verification"
                            });
                        }
                    }
                    else if (node.total_salience > verify_threshold_) {
                        tasks.push_back({
                            ActionType::COMPUTE_DERIVATION,
                            node.id,
                            node.total_salience,
                            "High Dependency Mass requires freshness"
                        });
                    }
                }
            }

            // Sort by priority
            std::sort(tasks.begin(), tasks.end(), [](const auto& a, const auto& b) {
                return a.priority > b.priority;
            });

            return tasks;
        }
    };

} // namespace attention
} // namespace aion

#endif // AION_ACTION_PLANNER_H
