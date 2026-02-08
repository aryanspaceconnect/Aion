#ifndef ALETHEIA_LINEAGE_MANAGER_H
#define ALETHEIA_LINEAGE_MANAGER_H

#include <cstdint>
#include <vector>
#include <string>
#include <mutex>
#include <iostream>
#include "PageManager.h"
#include "CausalGraph.h" // For CausalEdge

namespace aion {
namespace aletheia {

    /**
     * @brief The Lineage Manager.
     *
     * Handles the persistent storage of the Causal Graph (Lineage).
     * Uses a dynamic directory-based hashing scheme to map NodeIDs to Bucket Pages.
     *
     * Storage Architecture:
     * - Root Page: Stores metadata and pointers to Directory Pages.
     * - Directory Pages: Store mapping from Hash(NodeID) -> Bucket PageID.
     * - Bucket Pages: SlottedPages storing the actual CausalEdges.
     * - Overflow Pages: Linked list of SlottedPages for collision handling.
     *
     * This architecture allows dynamic growth without pre-allocating large contiguous blocks.
     */
    class LineageManager {
    public:
        static constexpr uint32_t DEFAULT_BUCKET_COUNT = 1024;
        static constexpr uint32_t MAGIC_NUMBER = 0x4C494E47; // "LING"

        /**
         * @brief Construct a new Lineage Manager.
         *
         * @param pm The PageManager instance.
         * @param root_page_id The ID of the root page. If INVALID_PAGE_ID, a new root page is allocated.
         */
        LineageManager(storage::PageManager& pm, storage::PageID root_page_id = storage::INVALID_PAGE_ID);

        /**
         * @brief Persist an edge to the lineage graph.
         *
         * Stores the edge in both forward (Src->Dst) and backward (Dst->Src) buckets
         * to allow efficient traversal in both directions.
         *
         * @param edge The edge to persist.
         */
        void persist_edge(const CausalEdge& edge);

        /**
         * @brief Retrieve edges for a given node.
         *
         * @param node The node ID to query.
         * @param forward If true, returns outgoing edges (Src == node). If false, returns incoming edges (Dst == node).
         * @return std::vector<CausalEdge> The list of edges.
         */
        std::vector<CausalEdge> get_edges(NodeID node, bool forward);

        /**
         * @brief Get the Root Page ID.
         * Useful for saving the state of the LineageManager in a system catalog.
         */
        storage::PageID get_root_page_id() const { return root_page_id_; }

    private:
        storage::PageManager& pm_;
        storage::PageID root_page_id_;
        size_t bucket_count_;
        std::mutex mutex_;

        // --- Internal Helper Methods ---

        /**
         * @brief Initializes a new Root Page and Directory structure.
         */
        void initialize_root();

        /**
         * @brief Loads the Root Page and verifies metadata.
         */
        void load_root();

        /**
         * @brief Gets (or allocates) the bucket page for a given hash.
         *
         * @param hash The hash of the key.
         * @param forward True for forward bucket, false for backward bucket.
         * @return storage::PageID The PageID of the bucket.
         */
        storage::PageID get_bucket_page_id(size_t hash, bool forward);

        /**
         * @brief Inserts an edge into a specific bucket.
         * Handles page overflow by chaining.
         */
        void insert_into_bucket(NodeID key, const CausalEdge& edge, bool forward);

        /**
         * @brief Reads edges from a specific bucket.
         * Follows overflow chains.
         */
        std::vector<CausalEdge> read_bucket(NodeID key, bool forward);

        // --- Internal Data Structures ---

        struct LineageRootHeader {
            uint32_t magic;
            uint32_t version;
            uint32_t bucket_count;
            uint32_t directory_page_ids[16]; // Fixed size directory pointers for now
        };

        // Helper to get directory index and offset
        std::pair<uint32_t, uint32_t> get_directory_coords(size_t bucket_index) const;
    };

} // namespace aletheia
} // namespace aion

#endif // ALETHEIA_LINEAGE_MANAGER_H
