#include "../include/LineageManager.h"
#include "../include/SlottedPage.h"
#include <cstring>
#include <iostream>

namespace aion {
namespace aletheia {

    LineageManager::LineageManager(storage::PageManager& pm, storage::PageID root_page_id)
        : pm_(pm), root_page_id_(root_page_id), bucket_count_(DEFAULT_BUCKET_COUNT) {

        if (root_page_id_ == storage::INVALID_PAGE_ID) {
            initialize_root();
        } else {
            load_root();
        }
    }

    void LineageManager::initialize_root() {
        std::unique_lock<std::mutex> lock(mutex_);

        // 1. Allocate Root Page
        root_page_id_ = pm_.allocatePage();
        auto& root_frame = pm_.fetchPage(root_page_id_);

        // Initialize Root Header
        LineageRootHeader* header = reinterpret_cast<LineageRootHeader*>(root_frame.data);
        std::memset(root_frame.data, 0, storage::PAGE_SIZE);

        header->magic = MAGIC_NUMBER;
        header->version = 1;
        header->bucket_count = DEFAULT_BUCKET_COUNT;

        // 2. Allocate Directory Pages
        // We need 2 directory pages for 2048 buckets (1024 forward + 1024 backward)
        // Each directory page holds PAGE_SIZE / 4 = 1024 entries.
        // So we need exactly 2 pages.

        for (int i = 0; i < 2; ++i) {
            storage::PageID dir_pid = pm_.allocatePage();
            header->directory_page_ids[i] = dir_pid;

            // Initialize Directory Page
            auto& dir_frame = pm_.fetchPage(dir_pid);
            storage::PageID* dir_entries = reinterpret_cast<storage::PageID*>(dir_frame.data);

            // Set all bucket pointers to INVALID
            for (size_t j = 0; j < storage::PAGE_SIZE / sizeof(storage::PageID); ++j) {
                dir_entries[j] = storage::INVALID_PAGE_ID;
            }

            pm_.unpinPage(dir_pid, true);
        }

        // Mark remaining directory pointers as invalid
        for (int i = 2; i < 16; ++i) {
            header->directory_page_ids[i] = storage::INVALID_PAGE_ID;
        }

        pm_.unpinPage(root_page_id_, true);
    }

    void LineageManager::load_root() {
        std::unique_lock<std::mutex> lock(mutex_);

        auto& root_frame = pm_.fetchPage(root_page_id_);
        const LineageRootHeader* header = reinterpret_cast<const LineageRootHeader*>(root_frame.data);

        if (header->magic != MAGIC_NUMBER) {
            pm_.unpinPage(root_page_id_, false);
            throw std::runtime_error("LineageManager: Invalid Magic Number in Root Page");
        }

        bucket_count_ = header->bucket_count;
        pm_.unpinPage(root_page_id_, false);
    }

    std::pair<uint32_t, uint32_t> LineageManager::get_directory_coords(size_t bucket_index) const {
        size_t entries_per_page = storage::PAGE_SIZE / sizeof(storage::PageID);
        return { (uint32_t)(bucket_index / entries_per_page), (uint32_t)(bucket_index % entries_per_page) };
    }

    storage::PageID LineageManager::get_bucket_page_id(size_t hash, bool forward) {
        // Calculate global bucket index
        // Forward: [0 ... bucket_count - 1]
        // Backward: [bucket_count ... 2*bucket_count - 1]
        size_t global_index = (hash % bucket_count_) + (forward ? 0 : bucket_count_);

        auto coords = get_directory_coords(global_index);
        uint32_t dir_page_index = coords.first;
        uint32_t dir_page_offset = coords.second;

        // 1. Read Root to get Directory Page ID
        storage::PageID dir_pid = storage::INVALID_PAGE_ID;
        {
            auto& root_frame = pm_.fetchPage(root_page_id_);
            const LineageRootHeader* header = reinterpret_cast<const LineageRootHeader*>(root_frame.data);
            if (dir_page_index >= 16) {
                pm_.unpinPage(root_page_id_, false);
                throw std::runtime_error("LineageManager: Bucket Index Out of Range");
            }
            dir_pid = header->directory_page_ids[dir_page_index];
            pm_.unpinPage(root_page_id_, false);
        }

        if (dir_pid == storage::INVALID_PAGE_ID) {
            throw std::runtime_error("LineageManager: Directory Page Not Allocated");
        }

        // 2. Read Directory Page to get Bucket Page ID
        storage::PageID bucket_pid = storage::INVALID_PAGE_ID;
        {
            auto& dir_frame = pm_.fetchPage(dir_pid);
            storage::PageID* entries = reinterpret_cast<storage::PageID*>(dir_frame.data);
            bucket_pid = entries[dir_page_offset];

            // 3. Allocate Bucket if needed
            if (bucket_pid == storage::INVALID_PAGE_ID) {
                bucket_pid = pm_.allocatePage();

                // Init new bucket page
                auto& bucket_frame = pm_.fetchPage(bucket_pid);
                storage::SlottedPage page(bucket_frame.data);
                page.init(bucket_pid);
                pm_.unpinPage(bucket_pid, true);

                // Update Directory
                entries[dir_page_offset] = bucket_pid;
                pm_.unpinPage(dir_pid, true); // Dirty
            } else {
                pm_.unpinPage(dir_pid, false);
            }
        }

        return bucket_pid;
    }

    void LineageManager::persist_edge(const CausalEdge& edge) {
        std::unique_lock<std::mutex> lock(mutex_);
        insert_into_bucket(edge.src, edge, true);
        insert_into_bucket(edge.dst, edge, false);
    }

    void LineageManager::insert_into_bucket(NodeID key, const CausalEdge& edge, bool forward) {
        size_t hash = std::hash<uint64_t>{}(key);
        storage::PageID current_pid = get_bucket_page_id(hash, forward);

        // Serialize Edge
        uint8_t buffer[128];
        if (CausalEdge::size() > 128) throw std::runtime_error("Edge too large");
        edge.serialize(buffer);

        // Prepare Payload: [Key][EdgeData]
        std::vector<uint8_t> payload;
        payload.resize(sizeof(NodeID) + CausalEdge::size());
        std::memcpy(payload.data(), &key, sizeof(NodeID));
        std::memcpy(payload.data() + sizeof(NodeID), buffer, CausalEdge::size());

        // Insert Loop (Handle Overflow)
        while (true) {
            auto& frame = pm_.fetchPage(current_pid);
            storage::SlottedPage page(frame.data);

            storage::SlotID slot = page.insert_record(payload);

            if (slot != storage::INVALID_SLOT_ID) {
                // Success
                pm_.unpinPage(current_pid, true);
                return;
            }

            // Overflow: Check for next page
            storage::PageID next_pid = page.header()->next_page_id;

            if (next_pid != storage::INVALID_PAGE_ID && next_pid != 0) {
                pm_.unpinPage(current_pid, false);
                current_pid = next_pid;
                continue;
            }

            // Allocate new overflow page
            storage::PageID new_overflow_pid = pm_.allocatePage();

            // Link Current -> New
            page.header()->next_page_id = new_overflow_pid;
            pm_.unpinPage(current_pid, true); // Save link

            // Init New Page
            auto& new_frame = pm_.fetchPage(new_overflow_pid);
            storage::SlottedPage new_page(new_frame.data);
            new_page.init(new_overflow_pid);
            new_page.header()->prev_page_id = current_pid;

            // Update loop variable to insert into new page next iteration
            pm_.unpinPage(new_overflow_pid, true); // Although we will fetch it immediately, good to follow protocol
            current_pid = new_overflow_pid;
        }
    }

    std::vector<CausalEdge> LineageManager::get_edges(NodeID node, bool forward) {
        std::unique_lock<std::mutex> lock(mutex_);
        size_t hash = std::hash<uint64_t>{}(node);

        // We need to handle the case where the bucket hasn't been allocated yet.
        // However, get_bucket_page_id allocates on demand.
        // For read, we should avoid allocation if possible?
        // But for simplicity/robustness, we can just use get_bucket_page_id (it will create an empty page, which is fine).
        // A better visionary approach: peek directory.

        size_t global_index = (hash % bucket_count_) + (forward ? 0 : bucket_count_);
        auto coords = get_directory_coords(global_index);
        uint32_t dir_page_index = coords.first;
        uint32_t dir_page_offset = coords.second;

        storage::PageID bucket_pid = storage::INVALID_PAGE_ID;

        // Peek Root/Directory without Allocating
        {
             auto& root_frame = pm_.fetchPage(root_page_id_);
             const LineageRootHeader* header = reinterpret_cast<const LineageRootHeader*>(root_frame.data);
             storage::PageID dir_pid = header->directory_page_ids[dir_page_index];
             pm_.unpinPage(root_page_id_, false);

             if (dir_pid != storage::INVALID_PAGE_ID) {
                 auto& dir_frame = pm_.fetchPage(dir_pid);
                 storage::PageID* entries = reinterpret_cast<storage::PageID*>(dir_frame.data);
                 bucket_pid = entries[dir_page_offset];
                 pm_.unpinPage(dir_pid, false);
             }
        }

        if (bucket_pid == storage::INVALID_PAGE_ID) {
            return {}; // No edges
        }

        std::vector<CausalEdge> results;
        storage::PageID current_pid = bucket_pid;

        while (current_pid != storage::INVALID_PAGE_ID && current_pid != 0) {
            auto& frame = pm_.fetchPage(current_pid);
            storage::SlottedPage page(frame.data);

            // Scan slots
            for (uint16_t i = 0; i < page.header()->slot_count; ++i) {
                uint16_t len;
                const uint8_t* ptr = page.get_record_raw(i, len);
                if (!ptr) continue;

                NodeID stored_key;
                std::memcpy(&stored_key, ptr, sizeof(NodeID));

                if (stored_key == node) {
                    results.push_back(CausalEdge::deserialize(ptr + sizeof(NodeID)));
                }
            }

            storage::PageID next_pid = page.header()->next_page_id;
            pm_.unpinPage(current_pid, false);

            if (next_pid == storage::INVALID_PAGE_ID) break;
            current_pid = next_pid;
        }

        return results;
    }

} // namespace aletheia
} // namespace aion
