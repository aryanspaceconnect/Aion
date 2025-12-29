#include "../include/CausalGraph.h"
#include <iostream>
#include <vector>
#include <cstring>

namespace aion {
namespace helixdb {

    /**
     * @brief Implementation of Causal Graph Persistence.
     *
     * Storage Strategy:
     * - We treat NodeID as a Key.
     * - We store a list of Edges as the Value.
     * - Since lists can be long, we use a specialized "EdgePage" format,
     *   which is a SlottedPage optimized for fixed-size CausalEdge structs.
     */

    class LineageManager {
    private:
        storage::PageManager& pm_;

        // Hash Table Metadata (Root Page)
        storage::PageID root_page_id_;
        size_t bucket_count_ = 1024; // Simple fixed hash table for prototype

    public:
        LineageManager(storage::PageManager& pm) : pm_(pm) {
            // Initialize or Load Root
            // For now, assume fixed buckets starting at Page 1000 (Arbitrary reservation)
        }

        void persist_edge(const CausalEdge& edge) {
            // 1. Persist Forward (Src -> Dst)
            insert_into_bucket(edge.src, edge, true);

            // 2. Persist Backward (Dst -> Src)
            insert_into_bucket(edge.dst, edge, false);
        }

        std::vector<CausalEdge> get_edges(NodeID node, bool forward) {
            return read_bucket(node, forward);
        }

    private:
        storage::PageID get_bucket_page(NodeID node, bool forward) {
            // Hash(Node) % Buckets
            // Offset logic...
            // For prototype:
            size_t hash = std::hash<uint64_t>{}(node);
            size_t bucket = hash % bucket_count_;

            // Forward buckets: [1000 ... 2023]
            // Backward buckets: [2024 ... 3047]
            return 1000 + bucket + (forward ? 0 : bucket_count_);
        }

        void insert_into_bucket(NodeID key, const CausalEdge& edge, bool forward) {
            storage::PageID pid = get_bucket_page(key, forward);

            // 1. Fetch Page
            auto& frame = pm_.fetchPage(pid);
            storage::SlottedPage page(frame.data);

            // Check if initialized
            if (page.header()->page_id == 0) {
                storage::SlottedPage::init(frame.data, pid);
            }

            // 2. Serialize Edge
            uint8_t buffer[128]; // CausalEdge::size() is small (~30 bytes)
            edge.serialize(buffer);

            // 3. Insert
            // We need to tag this edge with the KEY (NodeID) because of hash collisions.
            // Payload: [Key][EdgeData]
            std::vector<uint8_t> payload;
            payload.resize(sizeof(NodeID) + CausalEdge::size());
            std::memcpy(payload.data(), &key, sizeof(NodeID));
            std::memcpy(payload.data() + sizeof(NodeID), buffer, CausalEdge::size());

            // Insert into Slotted Page
            storage::SlotID slot = page.insert_record(payload.data(), payload.size());

            if (slot == storage::INVALID_SLOT_ID) {
                // Overflow handling (Split / Chaining)
                // For prototype depth: We assume it fits or fail.
                std::cerr << "LineageManager: Bucket Full for Node " << key << std::endl;
            }

            pm_.unpinPage(pid, true);
        }

        std::vector<CausalEdge> read_bucket(NodeID key, bool forward) {
            storage::PageID pid = get_bucket_page(key, forward);
            auto& frame = pm_.fetchPage(pid);
            storage::SlottedPage page(frame.data);

            if (page.header()->page_id == 0) {
                pm_.unpinPage(pid, false);
                return {};
            }

            std::vector<CausalEdge> results;

            // Scan all slots (Hash Collision Resolution: Linear Scan in Bucket)
            for (uint16_t i = 0; i < page.header()->slot_count; ++i) {
                uint16_t len;
                const uint8_t* ptr = page.get_record_raw(i, len);
                if (!ptr) continue;

                // Read Key
                NodeID stored_key;
                std::memcpy(&stored_key, ptr, sizeof(NodeID));

                if (stored_key == key) {
                    // Match
                    results.push_back(CausalEdge::deserialize(ptr + sizeof(NodeID)));
                }
            }

            pm_.unpinPage(pid, false);
            return results;
        }
    };

}
}
