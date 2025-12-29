#ifndef HELIX_SLOTTED_PAGE_H
#define HELIX_SLOTTED_PAGE_H

#include <cstdint>
#include <cstring>
#include <stdexcept>
#include <vector>
#include <iostream>
#include <algorithm>
#include "../../libaion/include/AionString.h"
#include "PageManager.h"

namespace aion {
namespace storage {

    /**
     * @brief HelixDB Slotted Page Architecture.
     *
     * FIRST PRINCIPLES:
     * 1. Variable Length Data: String keys and Posting Lists cannot use fixed arrays.
     * 2. Indirection: We address records by (PageID, SlotID). The SlotID points to an offset.
     *    This allows us to move records within the page (defragmentation) without changing external pointers.
     * 3. Layout:
     *    [PageHeader]
     *    [Slot 0] [Slot 1] [Slot 2] ... -> Grows Forward
     *    ... Free Space ...
     *    <- Grows Backward ... [Record 2] [Record 1] [Record 0]
     */

    // Constants
    // PAGE_SIZE defined in PageManager.h
    constexpr uint16_t INVALID_SLOT_ID = 0xFFFF;
    constexpr uint16_t INVALID_OFFSET = 0xFFFF;

    using SlotID = uint16_t;
    using Offset = uint16_t;

    // --- Structures ---

    struct PageHeader {
        uint64_t page_lsn;      // Log Sequence Number (Recovery)
        uint32_t page_id;       // Self ID
        uint32_t prev_page_id;  // Doubly Linked List (Scans)
        uint32_t next_page_id;

        uint16_t free_space_pointer; // Offset to start of data heap (grows backward from end)
        uint16_t slot_count;         // Number of slots (active + dead)
        uint16_t tuple_count;        // Number of active tuples
        uint16_t free_space;         // Total free bytes (contiguous + fragmented? No, just contiguous usually, or requires calc)

        // Flags
        uint8_t flags; // 0x01 = Dirty, 0x02 = Compressed
    };

    struct Slot {
        uint16_t offset;
        uint16_t length;

        bool is_empty() const { return length == 0; }
    };

    /**
     * @brief A wrapper around a raw 4KB memory block implementing Slotted Page logic.
     * Does NOT own the memory (BufferPool owns it).
     */
    class SlottedPage {
    private:
        uint8_t* data_; // Raw 4KB buffer

    public:
        // Helper accessors
        PageHeader* header() { return reinterpret_cast<PageHeader*>(data_); }
        const PageHeader* header() const { return reinterpret_cast<const PageHeader*>(data_); }

        Slot* slots() { return reinterpret_cast<Slot*>(data_ + sizeof(PageHeader)); }
        const Slot* slots() const { return reinterpret_cast<const Slot*>(data_ + sizeof(PageHeader)); }

        // --- Initialization ---

        SlottedPage(void* raw_data) : data_(reinterpret_cast<uint8_t*>(raw_data)) {}

        static void init(void* raw_data, uint32_t page_id) {
            std::memset(raw_data, 0, PAGE_SIZE);
            auto* h = reinterpret_cast<PageHeader*>(raw_data);

            h->page_id = page_id;
            h->free_space_pointer = PAGE_SIZE; // Start at end
            h->free_space = PAGE_SIZE - sizeof(PageHeader); // Approximate initial free
            h->slot_count = 0;
            h->tuple_count = 0;
            h->prev_page_id = 0xFFFFFFFF;
            h->next_page_id = 0xFFFFFFFF;
        }

        // --- Core Operations ---

        /**
         * @brief Insert a variable length record.
         * @return SlotID or INVALID_SLOT_ID if no space.
         */
        SlotID insert_record(const uint8_t* record_data, uint16_t length) {
            // 1. Check Space
            // Need space for: Record Length + Slot (if new)
            // But we might reuse a dead slot.

            // Simplified check: Contiguous free space
            // Space between end of slots and start of data heap.
            uint16_t slots_end = sizeof(PageHeader) + (header()->slot_count * sizeof(Slot));
            uint16_t heap_start = header()->free_space_pointer;
            int32_t available = heap_start - slots_end; // Signed to detect overlap

            if (available < (int32_t)(length + sizeof(Slot))) {
                // Try compacting first?
                compact();
                slots_end = sizeof(PageHeader) + (header()->slot_count * sizeof(Slot));
                heap_start = header()->free_space_pointer;
                available = heap_start - slots_end;

                if (available < (int32_t)(length + sizeof(Slot))) {
                    return INVALID_SLOT_ID; // Full
                }
            }

            // 2. Find Slot
            // Scan for empty slot first to reuse?
            SlotID slot_id = header()->slot_count;
            Slot* slot_ptr = nullptr;

            for(SlotID i=0; i<header()->slot_count; ++i) {
                if (slots()[i].length == 0) {
                    // Reuse this slot?
                    // Depends on policy. Reusing keeps Slot Array small but might fragment logical order.
                    // For heap files, reuse is good.
                    // Let's assume append-only slots for now for simplicity, or reuse if we implement freelist.
                    // We'll append for now.
                }
            }

            // 3. Allocate Data Space (Backwards)
            header()->free_space_pointer -= length;
            uint16_t offset = header()->free_space_pointer;

            // 4. Write Data
            std::memcpy(data_ + offset, record_data, length);

            // 5. Update Slot
            slot_ptr = &slots()[slot_id];
            slot_ptr->offset = offset;
            slot_ptr->length = length;

            header()->slot_count++;
            header()->tuple_count++;
            header()->free_space -= (length + sizeof(Slot)); // Approximate

            return slot_id;
        }

        /**
         * @brief Read a record.
         */
        void get_record(SlotID slot_id, std::vector<uint8_t>& out_buffer) const {
            if (slot_id >= header()->slot_count) throw std::out_of_range("Invalid SlotID");

            const Slot& s = slots()[slot_id];
            if (s.length == 0) return; // Deleted

            out_buffer.resize(s.length);
            std::memcpy(out_buffer.data(), data_ + s.offset, s.length);
        }

        // Zero-copy view
        const uint8_t* get_record_raw(SlotID slot_id, uint16_t& out_len) const {
            if (slot_id >= header()->slot_count) return nullptr;
            const Slot& s = slots()[slot_id];
            if (s.length == 0) return nullptr;

            out_len = s.length;
            return data_ + s.offset;
        }

        /**
         * @brief Delete a record.
         * Just marks length = 0. Does not shift memory immediately (Lazy).
         */
        void delete_record(SlotID slot_id) {
            if (slot_id >= header()->slot_count) return;

            Slot& s = slots()[slot_id];
            if (s.length > 0) {
                header()->tuple_count--;
                // We do NOT update free_space here because the hole is not yet usable contiguous space.
                // It becomes usable only after compaction.
                s.length = 0; // Tombstone
                s.offset = 0;
            }
        }

        /**
         * @brief Update record.
         * If new size <= old size, inplace.
         * If larger, delete and insert (move).
         */
        bool update_record(SlotID slot_id, const uint8_t* data, uint16_t length) {
            if (slot_id >= header()->slot_count) return false;

            Slot& s = slots()[slot_id];

            if (length <= s.length) {
                // In-place update
                // Note: We waste (s.length - length) bytes. Fragmentation.
                std::memcpy(data_ + s.offset, data, length);
                // Should we update s.length?
                // If we do, we create a hole. If we don't, we carry garbage.
                // Correct approach: Update length. The extra bytes at end become a hole.
                s.length = length;
                return true;
            } else {
                // Not enough space. Must move.
                // 1. Check if enough free space elsewhere
                // 2. If so, move.
                // 3. If not, page split (handled by caller BTree).

                // For SlottedPage level, we try to re-allocate
                uint16_t slots_end = sizeof(PageHeader) + (header()->slot_count * sizeof(Slot));
                uint16_t heap_start = header()->free_space_pointer;
                int32_t available = heap_start - slots_end;

                if (available >= length) {
                    header()->free_space_pointer -= length;
                    uint16_t new_offset = header()->free_space_pointer;
                    std::memcpy(data_ + new_offset, data, length);

                    s.offset = new_offset;
                    s.length = length;
                    return true;
                }

                // Try compact
                compact();
                // Retry logic...
                return false;
            }
        }

        /**
         * @brief Defragment the page.
         * Shifts all records to the end of the page to close holes.
         * Resets free_space_pointer.
         */
        void compact() {
            // 1. Create temp buffer for pointers to slots
            // We need to sort slots by offset (descending) to move them safely?
            // Actually, we can just rebuild the heap linearly.

            // Strategy:
            // We cannot alloc 4KB on stack easily.
            // We want to do this in-place or with minimal buffer.
            // Let's use a simple approach:
            // Iterate all valid slots. Copy them to a temp buffer.
            // Reset pointers. Copy back.
            // Requires 4KB temp memory.

            uint8_t temp[PAGE_SIZE]; // Stack allocation? 4KB is borderline for kernel stack, fine for user.
            uint16_t current_heap_ptr = PAGE_SIZE;

            std::vector<SlotID> valid_slots;
            valid_slots.reserve(header()->slot_count);

            for(SlotID i=0; i<header()->slot_count; ++i) {
                if (slots()[i].length > 0) {
                    valid_slots.push_back(i);
                }
            }

            // We don't change SlotIDs! That would break external references.
            // We only move data.

            for (SlotID id : valid_slots) {
                Slot& s = slots()[id];
                uint16_t len = s.length;
                current_heap_ptr -= len;

                // Copy from REAL page to TEMP at new location
                std::memcpy(temp + current_heap_ptr, data_ + s.offset, len);

                // Update Slot in Real Page (offset changes, ID stays same)
                s.offset = current_heap_ptr;
            }

            // Now copy temp heap back to real page
            // Region: [current_heap_ptr ... PAGE_SIZE]
            size_t heap_size = PAGE_SIZE - current_heap_ptr;
            std::memcpy(data_ + current_heap_ptr, temp + current_heap_ptr, heap_size);

            // Update Header
            header()->free_space_pointer = current_heap_ptr;
            // Update free space count?
        }

        // Debug
        void print_info() const {
            std::cout << "PageID: " << header()->page_id
                      << " Slots: " << header()->slot_count
                      << " Tuples: " << header()->tuple_count
                      << " FreePtr: " << header()->free_space_pointer << std::endl;
        }
    };

} // namespace storage
} // namespace aion

#endif // HELIX_SLOTTED_PAGE_H
