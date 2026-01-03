#ifndef ALETHEIA_SLOTTED_PAGE_H
#define ALETHEIA_SLOTTED_PAGE_H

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

    constexpr uint16_t INVALID_SLOT_ID = 0xFFFF;
    constexpr uint16_t INVALID_OFFSET = 0xFFFF;

    using SlotID = uint16_t;
    using Offset = uint16_t;

    struct PageHeader {
        uint64_t page_lsn;      // Log Sequence Number (Recovery)
        uint32_t page_id;       // Self ID
        uint32_t prev_page_id;  // Doubly Linked List (Scans)
        uint32_t next_page_id;

        uint16_t free_space_pointer; // Offset to start of data heap (grows backward from end)
        uint16_t slot_count;         // Number of slots (active + dead)
        uint16_t tuple_count;        // Number of active tuples
        uint16_t free_space;         // Total free bytes

        uint8_t flags; // 0x01 = Dirty, 0x02 = Compressed
    };

    struct Slot {
        uint16_t offset;
        uint16_t length;
        bool is_empty() const { return length == 0; }
    };

    class SlottedPage {
    private:
        uint8_t* data_; // Raw 4KB buffer

    public:
        PageHeader* header() { return reinterpret_cast<PageHeader*>(data_); }
        const PageHeader* header() const { return reinterpret_cast<const PageHeader*>(data_); }
        Slot* slots() { return reinterpret_cast<Slot*>(data_ + sizeof(PageHeader)); }
        const Slot* slots() const { return reinterpret_cast<const Slot*>(data_ + sizeof(PageHeader)); }

        SlottedPage(void* raw_data) : data_(reinterpret_cast<uint8_t*>(raw_data)) {}

        void init(uint32_t page_id) {
            std::memset(data_, 0, PAGE_SIZE);
            auto* h = header();
            h->page_id = page_id;
            h->free_space_pointer = PAGE_SIZE; // Start at end
            h->free_space = PAGE_SIZE - sizeof(PageHeader); // Approximate initial free
            h->slot_count = 0;
            h->tuple_count = 0;
            h->prev_page_id = 0xFFFFFFFF;
            h->next_page_id = 0xFFFFFFFF;
        }

        uint16_t free_space() const {
            return header()->free_space_pointer - (sizeof(PageHeader) + header()->slot_count * sizeof(Slot));
        }

        SlotID insert_record(const std::vector<uint8_t>& record) {
            return insert_record(record.data(), (uint16_t)record.size());
        }

        SlotID insert_record(const uint8_t* record_data, uint16_t length) {
            uint16_t slots_end = sizeof(PageHeader) + (header()->slot_count * sizeof(Slot));
            uint16_t heap_start = header()->free_space_pointer;
            int32_t available = heap_start - slots_end;

            if (available < (int32_t)(length + sizeof(Slot))) {
                compact();
                slots_end = sizeof(PageHeader) + (header()->slot_count * sizeof(Slot));
                heap_start = header()->free_space_pointer;
                available = heap_start - slots_end;
                if (available < (int32_t)(length + sizeof(Slot))) {
                    return INVALID_SLOT_ID;
                }
            }

            SlotID slot_id = header()->slot_count;
            header()->free_space_pointer -= length;
            uint16_t offset = header()->free_space_pointer;

            std::memcpy(data_ + offset, record_data, length);

            Slot* slot_ptr = &slots()[slot_id];
            slot_ptr->offset = offset;
            slot_ptr->length = length;

            header()->slot_count++;
            header()->tuple_count++;
            header()->free_space -= (length + sizeof(Slot));
            return slot_id;
        }

        void get_record(SlotID slot_id, std::vector<uint8_t>& out_buffer) const {
            if (slot_id >= header()->slot_count) throw std::out_of_range("Invalid SlotID");
            const Slot& s = slots()[slot_id];
            if (s.length == 0) return;
            out_buffer.resize(s.length);
            std::memcpy(out_buffer.data(), data_ + s.offset, s.length);
        }

        const uint8_t* get_record_raw(SlotID slot_id, uint16_t& out_len) const {
            if (slot_id >= header()->slot_count) return nullptr;
            const Slot& s = slots()[slot_id];
            if (s.length == 0) return nullptr;
            out_len = s.length;
            return data_ + s.offset;
        }

        void delete_record(SlotID slot_id) {
            if (slot_id >= header()->slot_count) return;
            Slot& s = slots()[slot_id];
            if (s.length > 0) {
                header()->tuple_count--;
                s.length = 0;
                s.offset = 0;
            }
        }

        bool update_record(SlotID slot_id, const uint8_t* data, uint16_t length) {
            if (slot_id >= header()->slot_count) return false;
            Slot& s = slots()[slot_id];

            if (length <= s.length) {
                std::memcpy(data_ + s.offset, data, length);
                s.length = length;
                return true;
            } else {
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
                compact();
                return false;
            }
        }

        void compact() {
            uint8_t temp[PAGE_SIZE];
            uint16_t current_heap_ptr = PAGE_SIZE;

            std::vector<SlotID> valid_slots;
            valid_slots.reserve(header()->slot_count);

            for(SlotID i=0; i<header()->slot_count; ++i) {
                if (slots()[i].length > 0) {
                    valid_slots.push_back(i);
                }
            }

            for (SlotID id : valid_slots) {
                Slot& s = slots()[id];
                uint16_t len = s.length;
                current_heap_ptr -= len;
                std::memcpy(temp + current_heap_ptr, data_ + s.offset, len);
                s.offset = current_heap_ptr;
            }

            size_t heap_size = PAGE_SIZE - current_heap_ptr;
            std::memcpy(data_ + current_heap_ptr, temp + current_heap_ptr, heap_size);
            header()->free_space_pointer = current_heap_ptr;
        }

        void print_info() const {
            std::cout << "PageID: " << header()->page_id
                      << " Slots: " << header()->slot_count
                      << " Tuples: " << header()->tuple_count
                      << " FreePtr: " << header()->free_space_pointer << std::endl;
        }
    };

}
}

#endif
