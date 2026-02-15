#include <vector>
#include <string>
#include <string_view>
#include <mutex>
#include <thread>
#include <atomic>
#include "../../../libaion/include/AionMap.h"
#include "../../../libaion/include/AionVector.h"
#include "../../include/AletheiaIndex.h"

namespace aion {
namespace indexing {

    // FIRST PRINCIPLES:
    // 1. Write Amplification vs Read Amplification.
    //    LSM favors Writes (Append only). B-Tree favors Reads.
    //    We use a Hybrid: In-Memory Buffer (LSM) + On-Disk B-Tree.

    struct InvertedList {
        std::vector<uint64_t> doc_ids;
    };

    class Indexer {
    private:
        // MemTable
        aion::Map<std::string, InvertedList> mem_table_;
        std::mutex mutex_;
        size_t mem_size_ = 0;
        const size_t FLUSH_THRESHOLD = 64 * 1024 * 1024; // 64MB

        // Disk Index
        AletheiaIndex& disk_index_;

    public:
        Indexer(AletheiaIndex& disk_index) : disk_index_(disk_index) {}

        void add_document(uint64_t doc_id, const std::string& content) {
            // 1. Tokenize (Zero-Copy)
            std::vector<std::string_view> tokens;
            std::string_view content_view(content);
            size_t start = 0;
            for (size_t i = 0; i < content_view.length(); ++i) {
                if (content_view[i] == ' ') {
                    if (i > start) tokens.emplace_back(content_view.substr(start, i - start));
                    start = i + 1;
                }
            }
            if (start < content_view.length()) tokens.emplace_back(content_view.substr(start));

            // 2. Insert to MemTable
            std::unique_lock<std::mutex> lock(mutex_);
            for (const auto& term : tokens) {
                // mem_table_.get(term) -> append
                // Need to fix AionMap API for non-pointer types or implement operator[] properly
                // Placeholder logic (requires string conversion from view):
                // mem_table_[std::string(term)].doc_ids.push_back(doc_id);
                // mem_size_ += term.length() + 8;
            }

            // 3. Check Flush
            if (mem_size_ > FLUSH_THRESHOLD) {
                flush();
            }
        }

        void flush() {
            // Move MemTable to immutable table for background thread
            // Here: Synchronous flush for prototype

            std::cout << "[Indexer] Flushing " << mem_size_ << " bytes to disk..." << std::endl;

            // Iterate MemTable and write to AletheiaIndex (B+ Tree)
            // for (auto& entry : mem_table_) {
            //     disk_index_.merge(entry.key, entry.value.doc_ids);
            // }

            // Clear
            // mem_table_.clear();
            mem_size_ = 0;
        }
    };

} // namespace indexing
} // namespace aion
