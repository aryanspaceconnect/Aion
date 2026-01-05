#ifndef ALETHEIA_CAUSAL_GRAPH_H
#define ALETHEIA_CAUSAL_GRAPH_H

#include <cstdint>
#include <vector>
#include <string>
#include <optional>
#include <functional>
#include "PageManager.h"
#include "SlottedPage.h"
#include "Transaction.h"

namespace aion {
namespace aletheia {

    /**
     * @brief The Causal Graph Engine.
     *
     * FIRST PRINCIPLES:
     * 1. Causality is structural. It must be persisted like data.
     * 2. Invalidation is traversal. When a node changes, we walk the graph to find impacts.
     * 3. Lazy Re-computation. We mark nodes as 'Dirty' rather than deleting them immediately.
     */

    using NodeID = uint64_t; // Maps to (PageID, SlotID) of the Artifact
    using AgentID = uint32_t; // ID of the process/logic that created the edge

    enum class EdgeType : uint8_t {
        HARD_DEPENDENCY = 0x01, // If Src dies, Dst dies. (e.g. Document -> Section)
        DERIVATION      = 0x02, // Dst = Func(Src). If Src changes, Dst is Dirty. (e.g. HTML -> Text)
        REFERENCE       = 0x03, // Soft link. (e.g. Hyperlink)
        COPY            = 0x04  // Clone.
    };

    struct CausalEdge {
        NodeID src;
        NodeID dst;
        EdgeType type;
        AgentID agent;
        uint64_t timestamp;

        // Serialization for SlottedPage
        static size_t size() { return sizeof(NodeID)*2 + sizeof(EdgeType) + sizeof(AgentID) + sizeof(uint64_t); }

        void serialize(uint8_t* ptr) const {
            std::memcpy(ptr, &src, sizeof(src)); ptr += sizeof(src);
            std::memcpy(ptr, &dst, sizeof(dst)); ptr += sizeof(dst);
            std::memcpy(ptr, &type, sizeof(type)); ptr += sizeof(type);
            std::memcpy(ptr, &agent, sizeof(agent)); ptr += sizeof(agent);
            std::memcpy(ptr, &timestamp, sizeof(timestamp));
        }

        static CausalEdge deserialize(const uint8_t* ptr) {
            CausalEdge e;
            std::memcpy(&e.src, ptr, sizeof(e.src)); ptr += sizeof(e.src);
            std::memcpy(&e.dst, ptr, sizeof(e.dst)); ptr += sizeof(e.dst);
            std::memcpy(&e.type, ptr, sizeof(e.type)); ptr += sizeof(e.type);
            std::memcpy(&e.agent, ptr, sizeof(e.agent)); ptr += sizeof(e.agent);
            std::memcpy(&e.timestamp, ptr, sizeof(e.timestamp));
            return e;
        }
    };

    /**
     * @brief Manages the persistent Directed Acyclic Graph of dependencies.
     * Stores edges in a separate "System Table" or dedicated Page Range.
     *
     * Storage Layout:
     * - We need fast lookups for:
     *   1. Forward: Get all children of X (Invalidation)
     *   2. Backward: Get all parents of Y (Provenance)
     *
     * Implementation:
     * - Two B+ Trees? (Src -> [Dst list], Dst -> [Src list])
     * - Or Adjacency List stored in SlottedPages indexed by NodeID.
     *
     * Let's use Index-Backed Adjacency Lists.
     */
    class CausalGraph {
    private:
        storage::PageManager& pm_;
        // In-memory cache of active dependencies?
        // For prototype, we assume direct access via Index (Stubbed).

    public:
        CausalGraph(storage::PageManager& pm) : pm_(pm) {}

        /**
         * @brief Register a causal link.
         * "Dst exists because Src exists, transformed by Agent."
         */
        void link(NodeID src, NodeID dst, EdgeType type, AgentID agent) {
            // 1. Create Edge Record
            CausalEdge edge = {src, dst, type, agent, 0}; // Time?

            // 2. Persist to Forward Index (Src -> Dst)
            // persist_edge(src, dst, type);

            // 3. Persist to Backward Index (Dst -> Src)
            // persist_edge(dst, src, type);
        }

        /**
         * @brief Invalidate downstream nodes.
         * Returns list of nodes that need re-computation.
         */
        std::vector<NodeID> invalidate(NodeID target) {
            std::vector<NodeID> dirty_list;
            std::vector<NodeID> stack;
            stack.push_back(target);

            // BFS/DFS
            while (!stack.empty()) {
                NodeID curr = stack.back();
                stack.pop_back();

                // Get Children
                std::vector<CausalEdge> children = get_forward_edges(curr);
                for (const auto& edge : children) {
                    if (edge.type == EdgeType::DERIVATION || edge.type == EdgeType::HARD_DEPENDENCY) {
                        dirty_list.push_back(edge.dst);
                        stack.push_back(edge.dst);
                    }
                }
            }
            return dirty_list;
        }

        /**
         * @brief Provenance Query.
         * "Why does this exist?"
         */
        std::vector<CausalEdge> explain(NodeID target) {
            return get_backward_edges(target);
        }

    private:
        std::vector<CausalEdge> get_forward_edges(NodeID src) {
            // Lookup in B+ Tree (Src -> List<Edge>)
            // Stubbed
            return {};
        }

        std::vector<CausalEdge> get_backward_edges(NodeID dst) {
            // Lookup in B+ Tree (Dst -> List<Edge>)
            // Stubbed
            return {};
        }
    };

} // namespace aletheia
} // namespace aion

#endif // ALETHEIA_CAUSAL_GRAPH_H
