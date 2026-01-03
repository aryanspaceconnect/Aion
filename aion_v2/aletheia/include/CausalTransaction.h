#ifndef ALETHEIA_CAUSAL_TRANSACTION_H
#define ALETHEIA_CAUSAL_TRANSACTION_H

#include "Transaction.h"
#include "CausalGraph.h"
#include <vector>

namespace aion {
namespace aletheia {

    /**
     * @brief A Transaction that enforces Provenance.
     *
     * FIRST PRINCIPLES:
     * 1. No Data Orphanage: Data cannot exist without a parent or being a Root.
     * 2. Atomic Provenance: The data write and the lineage write happen in the same txn.
     */

    struct ProvenanceClaim {
        NodeID src_id;
        EdgeType type;
        AgentID agent;
    };

    class CausalTransaction {
    private:
        storage::Transaction* txn_;
        CausalGraph& graph_;
        std::vector<CausalEdge> lineage_buffer_;

    public:
        CausalTransaction(storage::Transaction* txn, CausalGraph& graph)
            : txn_(txn), graph_(graph) {}

        /**
         * @brief Insert Data with Provenance.
         */
        void insert_with_provenance(NodeID new_id, const std::vector<uint8_t>& data,
                                    const std::vector<ProvenanceClaim>& claims) {

            // 1. Write Data (Standard)
            // txn_->insert(...); // Logic omitted for abstraction

            // 2. Buffer Lineage
            for (const auto& claim : claims) {
                // Validation: Does src_id exist visible to this txn?
                // if (!visible(claim.src_id)) throw DependencyMissingException();

                CausalEdge edge = {
                    claim.src_id,
                    new_id,
                    claim.type,
                    claim.agent,
                    0 // Time
                };
                lineage_buffer_.push_back(edge);
            }
        }

        void commit() {
            // 1. Flush Lineage to Graph
            for (const auto& edge : lineage_buffer_) {
                graph_.link(edge.src, edge.dst, edge.type, edge.agent);
            }

            // 2. Commit Data Txn
            // txn_->commit();
        }
    };

}
}

#endif // ALETHEIA_CAUSAL_TRANSACTION_H
