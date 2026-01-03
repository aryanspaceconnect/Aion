#ifndef ALETHEIA_LINEAGE_GRAPH_H
#define ALETHEIA_LINEAGE_GRAPH_H

#include <cstdint>
#include <vector>
#include <string>
#include <unordered_map>
#include <mutex>
#include <optional>
#include "PageManager.h"

namespace aion {
namespace aletheia {

    /**
     * @brief The Lineage & Provenance Engine.
     *
     * FIRST PRINCIPLES:
     * 1. Data has momentum. It comes from somewhere.
     * 2. Validity is transitive. If Source is invalid, Derived is invalid.
     * 3. Graph Storage: Adjacency List stored in Aletheia pages.
     */

    using NodeID = uint64_t;

    enum class NodeType : uint8_t {
        SOURCE = 0x01,      // Raw Input (e.g. HTML)
        PROCESS = 0x02,     // Algorithm (e.g. Parser)
        ARTIFACT = 0x03     // Output (e.g. Index Term)
    };

    struct LineageNode {
        NodeID id;
        NodeType type;
        uint64_t timestamp;
        uint32_t agent_id;  // Who did this?
        // Payload: e.g. "Parser v2.1"
    };

    struct LineageEdge {
        NodeID src;
        NodeID dst;
        uint8_t type; // 0=Derivation, 1=Copy
    };

    class LineageGraph {
    private:
        // In-Memory Cache of the Graph (LRU)
        // Backed by Disk
        storage::PageManager& pm_;

        // Simplified Adjacency List for Prototype
        std::unordered_map<NodeID, std::vector<NodeID>> reverse_deps_; // DST -> [SRC]
        std::unordered_map<NodeID, std::vector<NodeID>> forward_deps_; // SRC -> [DST]

        std::mutex mutex_;

    public:
        LineageGraph(storage::PageManager& pm) : pm_(pm) {}

        void add_dependency(NodeID input, NodeID output, uint8_t type) {
            std::unique_lock<std::mutex> lock(mutex_);
            forward_deps_[input].push_back(output);
            reverse_deps_[output].push_back(input);
            // Persist edge to WAL/Page...
        }

        /**
         * @brief Taint Propagation.
         * If `bad_node` is invalid, find all downstream nodes.
         */
        std::vector<NodeID> get_impacted_nodes(NodeID bad_node) {
            std::unique_lock<std::mutex> lock(mutex_);
            std::vector<NodeID> impacted;
            std::vector<NodeID> stack;
            stack.push_back(bad_node);

            std::unordered_map<NodeID, bool> visited;
            visited[bad_node] = true;

            while (!stack.empty()) {
                NodeID curr = stack.back();
                stack.pop_back();
                impacted.push_back(curr);

                if (forward_deps_.count(curr)) {
                    for (NodeID child : forward_deps_[curr]) {
                        if (!visited[child]) {
                            visited[child] = true;
                            stack.push_back(child);
                        }
                    }
                }
            }
            return impacted;
        }

        /**
         * @brief Provenance Trace.
         * Explain *why* this node exists (Trace back to Source).
         */
        std::vector<NodeID> explain(NodeID artifact) {
            std::unique_lock<std::mutex> lock(mutex_);
            std::vector<NodeID> trace;
            // BFS/DFS backwards
            // Simplified: Just one path
            NodeID curr = artifact;
            while (true) {
                trace.push_back(curr);
                if (reverse_deps_.count(curr) && !reverse_deps_[curr].empty()) {
                    curr = reverse_deps_[curr][0]; // Pick first parent
                } else {
                    break;
                }
            }
            return trace;
        }
    };

}
}

#endif // ALETHEIA_LINEAGE_GRAPH_H
