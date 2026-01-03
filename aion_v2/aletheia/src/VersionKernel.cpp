#include "../include/VersionKernel.h"
#include <vector>
#include <iostream>

namespace aion {
namespace aletheia {

    // --- RLE Compression Implementation ---

    // Format: [ControlByte][Data...]
    // ControlByte:
    //   0-127: Literal Run (Copy next N bytes)
    //   128-255: Zero Run (Repeat 0 for N-128 bytes)

    std::vector<uint8_t> compress_rle(const std::vector<uint8_t>& in) {
        std::vector<uint8_t> out;
        size_t i = 0;
        while (i < in.size()) {
            if (in[i] == 0) {
                // Zero Run
                size_t run = 0;
                while (i + run < in.size() && in[i + run] == 0 && run < 127) {
                    run++;
                }
                out.push_back(128 + run);
                i += run;
            } else {
                // Literal Run
                size_t run = 0;
                while (i + run < in.size() && in[i + run] != 0 && run < 127) {
                    run++;
                }
                out.push_back(run);
                for (size_t k = 0; k < run; ++k) {
                    out.push_back(in[i + k]);
                }
                i += run;
            }
        }
        return out;
    }

    std::vector<uint8_t> decompress_rle(const std::vector<uint8_t>& in, size_t expected_size) {
        std::vector<uint8_t> out;
        out.reserve(expected_size);

        size_t i = 0;
        while (i < in.size()) {
            uint8_t ctrl = in[i++];
            if (ctrl >= 128) {
                // Zero Run
                size_t run = ctrl - 128;
                for (size_t k = 0; k < run; ++k) out.push_back(0);
            } else {
                // Literal
                size_t run = ctrl;
                for (size_t k = 0; k < run; ++k) {
                    out.push_back(in[i++]);
                }
            }
        }
        return out;
    }

    // --- Vacuum (Garbage Collection) ---

    // Vacuuming is complex.
    // We need to find "Unreachable Versions".
    // A version is reachable if:
    // 1. It is the Head (Current).
    // 2. It is part of a chain visible to an Active Transaction.

    // Algorithm:
    // 1. Compute `GlobalOldestTxnID` (Watermark).
    // 2. Any Delta with `txn_id < Watermark` is garbage?
    //    NO. If V_current was created at T=100, and Watermark=50.
    //    We need V_current.
    //    But if chain is V100 -> V90 -> V40 -> V10.
    //    And Watermark=50.
    //    We need V100 (Current).
    //    We need V90 (To travel back to 50).
    //    We need V40 (To travel back to 40).
    //    V10 is invisible to everyone (everyone reads >= 50).
    //    So we can prune V10.

    // Implementation:
    // Iterate all chains. Find cutoff point. Prune tail.

    class Vacuum {
    public:
        void prune_chain(storage::PageManager& pm, VersionPtr head_ptr, TxnID watermark) {
            VersionPtr curr = head_ptr;
            VersionPtr prev = VersionPtr::null(); // Pointer to update 'next' of valid node

            while (!curr.is_null()) {
                // Read Header
                auto& frame = pm.fetchPage(curr.page_id);
                uint8_t* ptr = static_cast<uint8_t*>(frame.data) + curr.offset;
                DeltaHeader* h = reinterpret_cast<DeltaHeader*>(ptr);

                TxnID ver_txn = h->txn_id;
                VersionPtr next = h->next_delta;

                pm.unpinPage(curr.page_id, false);

                if (ver_txn < watermark) {
                    // This version is older than watermark.
                    // It is the LAST valid version needed.
                    // Anything AFTER this (older) is garbage.

                    // Break the link
                    // We need to write to 'h' to set next=NULL?
                    // Wait, we unpinned. Need to re-pin dirty.

                    // Actually, we just stop traversing.
                    // But to reclaim space, we must mark 'next' pages/slots as free.

                    reclaim_chain(pm, next); // Recurse/Iterate to free

                    // Update this node's next to NULL
                    auto& dirty_frame = pm.fetchPage(curr.page_id);
                    DeltaHeader* dh = reinterpret_cast<DeltaHeader*>(static_cast<uint8_t*>(dirty_frame.data) + curr.offset);
                    dh->next_delta = VersionPtr::null();
                    pm.unpinPage(curr.page_id, true);
                    return;
                }

                prev = curr;
                curr = next;
            }
        }

        void reclaim_chain(storage::PageManager& pm, VersionPtr ptr) {
            while (!ptr.is_null()) {
                auto& frame = pm.fetchPage(ptr.page_id);
                DeltaHeader* h = reinterpret_cast<DeltaHeader*>(static_cast<uint8_t*>(frame.data) + ptr.offset);
                VersionPtr next = h->next_delta;

                // Mark this slot as free in HistoryPage
                // (Requires HistoryPage logic not yet implemented in PageManager context)
                // For now: Just log
                // std::cout << "Reclaiming Delta at " << ptr.page_id << ":" << ptr.offset << std::endl;

                pm.unpinPage(ptr.page_id, false); // Should be true if we updated freelist
                ptr = next;
            }
        }
    };

}
}
