#include <unordered_map>
#include <list>
#include <vector>
#include <mutex>
#include <cstring>
#include <iostream>

#include "../../core/src/sys/HardwareOracle.cpp"
#include "../../core/src/sys/NeuronAllocator.cpp"
#include "BlockManager.cpp"

namespace Aion {
namespace Aletheia {

struct PageFrame {
    uint8_t* data;
    bool dirty;
    bool pinned;
    int region_id;
    uint64_t page_id;
};

class PageCache {
private:
    size_t capacity_pages;
    std::unordered_map<uint64_t, std::list<uint64_t>::iterator> map; // Key -> LRU Position
    std::list<uint64_t> lru_list; // Key = (Region << 48) | Page
    std::unordered_map<uint64_t, PageFrame*> frames;

    BlockManager* disk;
    Sys::NeuronAllocator* allocator;
    std::mutex cache_mutex;

public:
    PageCache(BlockManager* dm, Sys::NeuronAllocator* na) : disk(dm), allocator(na) {
        // Hardware Awareness: Use 60% of available RAM
        auto hw = Sys::HardwareOracle::scan();
        size_t ram_bytes = hw.total_ram_mb * 1024 * 1024;
        size_t target_cache_size = ram_bytes * 0.6;

        capacity_pages = target_cache_size / 4096;

        // Safety cap for simulation/container environments (max 100MB)
        if (capacity_pages > 25000) capacity_pages = 25000;

        std::cout << "[PageCache] Initialized. Capacity: " << capacity_pages << " pages ("
                  << (capacity_pages * 4 / 1024) << " MB)" << std::endl;
    }

    // Get a pointer to a page (Read Path)
    uint8_t* get_page(int region, uint64_t page_id) {
        uint64_t key = make_key(region, page_id);
        std::lock_guard<std::mutex> lock(cache_mutex);

        // Hit
        if (frames.count(key)) {
            // Move to front of LRU (Recently Used)
            lru_list.erase(map[key]);
            lru_list.push_front(key);
            map[key] = lru_list.begin();
            return frames[key]->data;
        }

        // Miss - Need to fetch from Disk
        return load_from_disk(region, page_id, key);
    }

    // Mark a page as dirty (Write Path)
    void mark_dirty(int region, uint64_t page_id) {
        uint64_t key = make_key(region, page_id);
        std::lock_guard<std::mutex> lock(cache_mutex);
        if (frames.count(key)) {
            frames[key]->dirty = true;
        }
    }

    void flush_all() {
        std::lock_guard<std::mutex> lock(cache_mutex);
        for (auto& pair : frames) {
            PageFrame* f = pair.second;
            if (f->dirty) {
                disk->write_page(f->region_id, f->page_id, f->data);
                f->dirty = false;
            }
        }
    }

private:
    uint64_t make_key(int r, uint64_t p) {
        return ((uint64_t)r << 48) | p;
    }

    uint8_t* load_from_disk(int region, uint64_t page_id, uint64_t key) {
        // Evict if full
        if (frames.size() >= capacity_pages) {
            evict_lru();
        }

        // Allocate Memory (Aligned via NeuronAllocator)
        void* mem = allocator->allocate(4096);
        PageFrame* frame = new PageFrame();
        frame->data = (uint8_t*)mem;
        frame->region_id = region;
        frame->page_id = page_id;
        frame->dirty = false;
        frame->pinned = false;

        // Read from Disk
        if (!disk->read_page(region, page_id, frame->data)) {
            // New page or error, zero it out
            std::memset(frame->data, 0, 4096);
        }

        // Store in Cache
        frames[key] = frame;
        lru_list.push_front(key);
        map[key] = lru_list.begin();

        return frame->data;
    }

    void evict_lru() {
        // Simple LRU eviction
        uint64_t victim_key = lru_list.back();
        PageFrame* victim = frames[victim_key];

        // Write back if dirty
        if (victim->dirty) {
            disk->write_page(victim->region_id, victim->page_id, victim->data);
        }

        // Free memory
        allocator->deallocate(victim->data);
        delete victim;

        // Remove from maps
        frames.erase(victim_key);
        map.erase(victim_key);
        lru_list.pop_back();
    }
};

} // namespace Aletheia
} // namespace Aion
