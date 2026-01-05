#ifndef ALETHEIA_VERSION_KERNEL_H
#define ALETHEIA_VERSION_KERNEL_H

#include <cstdint>
#include <vector>
#include <atomic>
#include <optional>
#include <cstring>
#include <stdexcept>
#include <iostream>
#include "Transaction.h"
#include "PageManager.h"

namespace aion {
namespace aletheia {

    /**
     * @brief The Physics of Time in Aletheia.
     *
     * FIRST PRINCIPLES:
     * 1. The "Now" is just a cached projection of the "History".
     * 2. Storage must optimize for the "Now" (Read-Heavy) but preserve "History" (Write-Efficient).
     * 3. Delta Compression: Storing full row copies is wasteful. Most updates change <5% of bits.
     *    Solution: XOR-based Delta Chains.
     */

    // --- Types ---

    using TxnID = uint64_t;
    using LSN = uint64_t;

    // Address of a Version Record (PageID + Offset)
    struct VersionPtr {
        uint32_t page_id;
        uint16_t offset;

        bool is_null() const { return page_id == 0xFFFFFFFF; }
        static VersionPtr null() { return {0xFFFFFFFF, 0}; }

        bool operator==(const VersionPtr& other) const {
            return page_id == other.page_id && offset == other.offset;
        }
    };

    // --- Tuple Header (Embedded in SlottedPage) ---
    // Every record in the main heap starts with this.
    struct TupleHeader {
        TxnID min_txn_id;       // Created by
        TxnID max_txn_id;       // Deleted by (or infinity)
        VersionPtr prev_ver;    // Pointer to Undo Chain (Older version)
        uint16_t info_mask;     // Flags

        static const TxnID INF = 0xFFFFFFFFFFFFFFFF;
    };

    // --- Delta Record (Stored in History Pages) ---
    // Represents the transformation to get from Version N to Version N-1.
    // Format: [Header][DeltaPayload]
    struct DeltaHeader {
        TxnID txn_id;           // Transaction that created this version (originally)
        VersionPtr next_delta;  // Pointer to even older version
        uint16_t payload_len;
        uint8_t type;           // 0=FullImage, 1=XOR_Delta
    };

    /**
     * @brief Engine for managing time travel and visibility.
     */
    class VersionKernel {
    public:
        // --- XOR Delta Compression ---

        /**
         * @brief Compute the Delta between New and Old.
         * Algorithm: XOR bytes. Run-Length Encode the result?
         * Simplified for Speed: Store [Offset, Length, Bytes].
         * Even Simpler: Just XOR. If data is same size.
         * If size differs, fall back to Full Image.
         */
        static std::vector<uint8_t> compute_delta(const uint8_t* old_data, size_t old_len,
                                                  const uint8_t* new_data, size_t new_len) {
            if (old_len != new_len) {
                // Size change: Store Full Image of OLD
                std::vector<uint8_t> delta(1 + old_len);
                delta[0] = 0x00; // Type: Full
                std::memcpy(delta.data() + 1, old_data, old_len);
                return delta;
            }

            // Same size: Compute XOR
            std::vector<uint8_t> delta;
            delta.reserve(old_len + 1);
            delta.push_back(0x01); // Type: XOR

            // Optimization: Find ranges of difference
            // For now: Full XOR map
            // Ideally: We only store changed bytes.
            // Format: [Count][Offset][Data...]

            // Let's implement a simple Diff:
            // Iterate. If diff, start span.

            for (size_t i = 0; i < old_len; ++i) {
                if (old_data[i] != new_data[i]) {
                    // Diff found
                    // Simple: Store [Offset:2][Byte:1] for every diff? Overhead heavy for large blocks.
                    // Better: Store Full XOR mask? Good for high entropy.
                    // Let's store Full XOR for prototype to guarantee reconstruction correctness.
                    delta.push_back(old_data[i] ^ new_data[i]);
                } else {
                    delta.push_back(0);
                }
            }
            return delta;
        }

        /**
         * @brief Apply Delta to Current to get Previous.
         * Current XOR Delta = Previous.
         * Proof: A XOR (A XOR B) = B.
         */
        static std::vector<uint8_t> apply_delta(const uint8_t* current_data, size_t current_len,
                                                const std::vector<uint8_t>& delta) {
            if (delta.empty()) return {};

            uint8_t type = delta[0];
            if (type == 0x00) {
                // Full Image
                return std::vector<uint8_t>(delta.begin() + 1, delta.end());
            } else if (type == 0x01) {
                // XOR
                if (delta.size() - 1 != current_len) {
                    throw std::runtime_error("VersionKernel: Delta size mismatch");
                }
                std::vector<uint8_t> prev(current_len);
                for (size_t i = 0; i < current_len; ++i) {
                    prev[i] = current_data[i] ^ delta[i + 1];
                }
                return prev;
            }
            throw std::runtime_error("VersionKernel: Unknown Delta Type");
        }

        // --- Visibility Logic ---

        /**
         * @brief Checks if a tuple is visible to a transaction.
         *
         * Rules:
         * 1. Created by T_curr: Visible.
         * 2. Created by active txn T_other: Invisible.
         * 3. Created by committed T < T_read_ts: Visible (unless deleted).
         * 4. Deleted by committed T < T_read_ts: Invisible.
         */
        static bool is_visible(const TupleHeader& header, TxnID reader_id, TxnID read_ts,
                               const std::vector<TxnID>& active_txns) {

            // 1. Own changes
            if (header.min_txn_id == reader_id) {
                // If we deleted it, it's invisible
                if (header.max_txn_id == reader_id) return false;
                return true;
            }

            // 2. Created by active future/concurrent txn?
            if (header.min_txn_id > read_ts) return false;
            // Check active list (slow, optimize with CSN - Commit Sequence Number later)
            for (TxnID active : active_txns) {
                if (header.min_txn_id == active) return false;
            }

            // 3. Deleted?
            if (header.max_txn_id < read_ts) {
                // Deleted by committed transaction in the past
                // Need to check if deleter was active?
                // Simplified: If max_txn_id != INF and < read_ts, assume deleted.
                return false;
            }

            // If deleted by us
            if (header.max_txn_id == reader_id) return false;

            return true;
        }

        // --- Time Travel ---

        /**
         * @brief Reconstructs a tuple version at a specific timestamp.
         * Traverses the Delta Chain backwards.
         */
        static std::optional<std::vector<uint8_t>> reconstruct(
            storage::PageManager& pm,
            VersionPtr head_ptr,
            const std::vector<uint8_t>& current_payload,
            TxnID target_ts
        ) {
            // If current is visible, return it?
            // No, we assume current is NEWER than target_ts if we are calling this.

            std::vector<uint8_t> buffer = current_payload;
            VersionPtr ptr = head_ptr;

            while (!ptr.is_null()) {
                // Fetch Delta Record
                auto& frame = pm.fetchPage(ptr.page_id);
                uint8_t* page_data = static_cast<uint8_t*>(frame.data);

                // Read Delta Header
                // Warning: Unsafe pointer arithmetic if not validated
                DeltaHeader* h = reinterpret_cast<DeltaHeader*>(page_data + ptr.offset);

                if (h->txn_id <= target_ts) {
                    // This version is old enough (or the one we want).
                    // Apply this delta to get to this version state?
                    // Wait. Chain: V3 -> V2 -> V1.
                    // V3 is current. Delta(3->2) stored.
                    // If we want T=2.
                    // Apply Delta(3->2). Result is V2.
                    // Check V2.txn_id. If <= target, return V2.

                    buffer = apply_delta(buffer.data(), buffer.size(),
                        std::vector<uint8_t>(page_data + ptr.offset + sizeof(DeltaHeader),
                                             page_data + ptr.offset + sizeof(DeltaHeader) + h->payload_len));

                    pm.unpinPage(ptr.page_id, false);
                    return buffer;
                }

                // Apply delta to go back one step
                std::vector<uint8_t> delta_payload(page_data + ptr.offset + sizeof(DeltaHeader),
                                                   page_data + ptr.offset + sizeof(DeltaHeader) + h->payload_len);

                buffer = apply_delta(buffer.data(), buffer.size(), delta_payload);

                VersionPtr next = h->next_delta;
                pm.unpinPage(ptr.page_id, false);
                ptr = next;
            }

            return std::nullopt; // Version not found (too old / GC'd)
        }
    };

} // namespace aletheia
} // namespace aion

#endif // ALETHEIA_VERSION_KERNEL_H
