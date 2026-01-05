#include "../include/CausalGraph.h"
#include <unordered_set>
#include <queue>
#include <iostream>

// Implementation of the Invalidation Logic declared in CausalGraph.h
// Usually this would be part of LineageManager or separate class.
// For modularity, let's implement it as a standalone service using LineageManager.

namespace aion {
namespace aletheia {

    class TaintTracker {
    private:
        // We need access to the Persistence Layer
        // Assuming CausalGraph provides access or we pass LineageManager
        // For Builder Mode: We implement the logic assuming we can call get_edges.
        // I will declare a helper interface here.

        std::function<std::vector<CausalEdge>(NodeID)> get_children_;

    public:
        TaintTracker(std::function<std::vector<CausalEdge>(NodeID)> accessor)
            : get_children_(accessor) {}

        std::vector<NodeID> propagate_taint(NodeID root) {
            std::vector<NodeID> impacted;
            std::unordered_set<NodeID> visited;
            std::queue<NodeID> q;

            q.push(root);
            visited.insert(root);

            while (!q.empty()) {
                NodeID curr = q.front();
                q.pop();
                impacted.push_back(curr);

                // Fetch Dependents
                std::vector<CausalEdge> edges = get_children_(curr);

                for (const auto& edge : edges) {
                    if (visited.find(edge.dst) == visited.end()) {
                        // Filter types: Only propagate Hard or Derivation
                        if (edge.type == EdgeType::HARD_DEPENDENCY ||
                            edge.type == EdgeType::DERIVATION) {

                            visited.insert(edge.dst);
                            q.push(edge.dst);
                        }
                    } else {
                        // Cycle detected or multi-path (DAG).
                        // In DAG, visited check prevents redundant processing.
                        // If strict Tree required, this implies Cycle.
                        // Aletheia allows DAGs (Diamond Dependencies).
                    }
                }
            }

            return impacted;
        }
    };

}
}
