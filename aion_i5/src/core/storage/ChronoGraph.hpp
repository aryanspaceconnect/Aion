#pragma once

#include <vector>
#include <map>
#include <string>
#include <mutex>
#include <iostream>
#include <ctime>
#include <algorithm>

namespace Aion {
namespace I5 {
namespace Storage {

/**
 * @brief ChronoGraph
 * The Storage Engine of Time.
 *
 * INNOVATION:
 * Instead of overwriting pages, we append Deltas.
 * A Page is not 4KB. A Page is a history of edits.
 *
 * Capability:
 * read_page(id, timestamp) -> Returns the page as it looked at `timestamp`.
 * "Time Travel Debugging" built into the database kernel.
 */

struct Delta {
    uint64_t timestamp;
    std::vector<uint8_t> data; // Full copy for prototype, diff in prod
};

class ChronoPage {
public:
    std::vector<Delta> history;
    std::mutex mutex;

    void write(const std::vector<uint8_t>& data) {
        std::lock_guard<std::mutex> lock(mutex);
        uint64_t now = std::time(nullptr);
        // If rapid writes, increment nanoseconds (simulated)
        if (!history.empty() && history.back().timestamp >= now) {
            now = history.back().timestamp + 1;
        }
        history.push_back({now, data});
    }

    std::vector<uint8_t> read(uint64_t at_time) {
        std::lock_guard<std::mutex> lock(mutex);
        // Binary search for the version <= at_time
        if (history.empty()) return {};

        // Find first element > at_time, then go back one
        auto it = std::upper_bound(history.begin(), history.end(), at_time,
            [](uint64_t t, const Delta& d){ return t < d.timestamp; });

        if (it == history.begin()) return {}; // Requested time before genesis
        return std::prev(it)->data;
    }
};

class ChronoStorage {
    std::map<int, ChronoPage*> pages;
    std::mutex map_mutex;

public:
    void write(int page_id, const std::vector<uint8_t>& data) {
        std::lock_guard<std::mutex> lock(map_mutex);
        if (!pages.count(page_id)) pages[page_id] = new ChronoPage();
        pages[page_id]->write(data);
    }

    std::vector<uint8_t> read(int page_id, uint64_t timestamp = UINT64_MAX) {
        std::lock_guard<std::mutex> lock(map_mutex);
        if (!pages.count(page_id)) return {};
        return pages[page_id]->read(timestamp);
    }

    // Returns current HEAD timestamp
    uint64_t now() {
        return std::time(nullptr);
    }
};

}
}
}
