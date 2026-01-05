#ifndef ALETHEIA_FREE_SPACE_MAP_H
#define ALETHEIA_FREE_SPACE_MAP_H

#include "PageManager.h"
#include <mutex>
#include <vector>
#include <cmath>

namespace aion {
namespace storage {

    /**
     * @brief Free Space Map (FSM).
     *
     * FIRST PRINCIPLES:
     * 1. Space Granularity: We don't need exact byte count. 1% granularity is fine.
     * 2. Hierarchy: FSM Page -> Maps X Data Pages.
     * 3. Encoding: 1 Byte per Page. Value = Free Space / (PAGE_SIZE / 255).
     */

    const size_t FSM_ENTRY_COUNT = PAGE_SIZE; // 4096 entries per FSM page (1 byte each)

    class FreeSpaceMap {
    private:
        PageManager& pm_;
        std::mutex mutex_;

    public:
        FreeSpaceMap(PageManager& pm) : pm_(pm) {}

        /**
         * @brief Find a page with at least `needed` bytes.
         * @return PageID or INVALID_PAGE_ID.
         */
        PageID find_free_page(uint16_t needed) {
            std::unique_lock<std::mutex> lock(mutex_);

            // Calculate required threshold (0-255)
            uint8_t threshold = encode_free_space(needed);

            // Iterate FSM pages (Meta-pages)
            // Simplified: Assume Page 1 is the first FSM page.
            // Real implementation: FSM pages are interleaved.
            PageID fsm_page_id = 1; // 0 is Header/Root

            while (fsm_page_id < pm_.totalPages()) {
                Frame& frame = pm_.fetchPage(fsm_page_id);
                uint8_t* map = static_cast<uint8_t*>(frame.data);

                // Scan 4KB map
                // SIMD optimization possible here (find first byte >= threshold)
                for (size_t i = 0; i < FSM_ENTRY_COUNT; ++i) {
                    if (map[i] >= threshold) {
                        PageID actual_page = fsm_page_to_data_page(fsm_page_id, i);
                        pm_.unpinPage(fsm_page_id, false);
                        return actual_page;
                    }
                }

                pm_.unpinPage(fsm_page_id, false);
                fsm_page_id = next_fsm_page(fsm_page_id);
            }

            return INVALID_PAGE_ID; // Need to allocate new extent
        }

        /**
         * @brief Update the free space record for a page.
         */
        void update_space(PageID page_id, uint16_t free_bytes) {
            std::unique_lock<std::mutex> lock(mutex_);

            PageID fsm_id = data_page_to_fsm_page(page_id);
            size_t offset = data_page_to_fsm_offset(page_id);

            Frame& frame = pm_.fetchPage(fsm_id);
            uint8_t* map = static_cast<uint8_t*>(frame.data);

            map[offset] = encode_free_space(free_bytes);

            pm_.unpinPage(fsm_id, true); // Dirty
        }

    private:
        uint8_t encode_free_space(uint16_t bytes) {
            // Map 0-4096 -> 0-255
            return static_cast<uint8_t>(bytes / 16);
        }

        PageID fsm_page_to_data_page(PageID fsm_id, size_t offset) {
            // Logic depends on interleaving strategy
            // Assume 1 FSM page covers the NEXT 4096 pages.
            // FSM 1 covers 2..4097
            // FSM 4098 covers ...
            return fsm_id + 1 + offset;
        }

        PageID data_page_to_fsm_page(PageID page_id) {
            // Reverse mapping
            // Block size = 1 + 4096 = 4097
            return (page_id / 4097) * 4097 + 1; // Simplified
        }

        size_t data_page_to_fsm_offset(PageID page_id) {
            return (page_id % 4097) - 1;
        }

        PageID next_fsm_page(PageID current) {
            return current + 4097;
        }
    };

} // namespace storage
} // namespace aion

#endif // ALETHEIA_FREE_SPACE_MAP_H
