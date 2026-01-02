#ifndef HELIX_SLOTTED_PAGE_H
#define HELIX_SLOTTED_PAGE_H

#include <cstdint>
#include <cstring>
#include "PageManager.h"

namespace aion {
namespace storage {

    constexpr uint16_t INVALID_SLOT_ID = 0xFFFF;

    struct PageHeader {
        uint32_t page_id;
        uint16_t free_space_pointer;
        uint16_t slot_count;
    };

    struct Slot {
        uint16_t offset;
        uint16_t length;
    };

    class SlottedPage {
    private:
        uint8_t* data_;
    public:
        SlottedPage(void* data) : data_((uint8_t*)data) {}

        static void init(void* data, uint32_t pid) {
            std::memset(data, 0, PAGE_SIZE);
            auto* h = reinterpret_cast<PageHeader*>(data);
            h->page_id = pid;
            h->free_space_pointer = PAGE_SIZE;
        }

        uint16_t insert_record(const uint8_t* rec, uint16_t len) {
            auto* h = reinterpret_cast<PageHeader*>(data_);
            Slot* slots = reinterpret_cast<Slot*>(data_ + sizeof(PageHeader));

            // Allocate backward
            h->free_space_pointer -= len;
            std::memcpy(data_ + h->free_space_pointer, rec, len);

            // Add slot
            slots[h->slot_count] = { h->free_space_pointer, len };
            return h->slot_count++;
        }

        const uint8_t* get_record(uint16_t id, uint16_t& len) {
            auto* h = reinterpret_cast<PageHeader*>(data_);
            if (id >= h->slot_count) return nullptr;
            Slot* slots = reinterpret_cast<Slot*>(data_ + sizeof(PageHeader));
            len = slots[id].length;
            return data_ + slots[id].offset;
        }
    };
}
}
#endif
