#pragma once

#include <mutex>
#include <unordered_map>
#include <memory>
#include <vector>
#include <array>

namespace Aion {
namespace I5 {
namespace Storage {

/**
 * @brief DynamicLockManager
 * A highly scalable, sharded, reference-counted lock manager.
 *
 * Purpose:
 * Provides dynamic mutex allocation for an unbounded number of regions.
 * Replaces fixed-size arrays to eliminate false sharing and collision.
 *
 * Design:
 * - Sharded Map: Reduces lock contention on the map itself (64 shards).
 * - Reference Counting: Mutexes are created on demand and destroyed when not in use.
 * - RAII: ScopedRegionLock handles acquire/release automatically.
 */
class DynamicLockManager {
private:
    struct LockEntry {
        std::mutex mutex;
        int ref_count = 0;
    };

    struct Shard {
        std::mutex shard_mutex;
        std::unordered_map<int, LockEntry*> locks;
    };

    // 64 shards to minimize contention
    static constexpr size_t SHARD_COUNT = 64;
    std::array<Shard, SHARD_COUNT> shards;

    Shard& get_shard(int region_id) {
        // Use unsigned cast to handle negative IDs and distribute evenly
        return shards[static_cast<unsigned int>(region_id) % SHARD_COUNT];
    }

public:
    DynamicLockManager() {}

    // Disable copy/move
    DynamicLockManager(const DynamicLockManager&) = delete;
    DynamicLockManager& operator=(const DynamicLockManager&) = delete;

    /**
     * @brief ScopedRegionLock
     * RAII wrapper for acquiring and releasing a region lock.
     */
    class ScopedRegionLock {
        friend class DynamicLockManager;
        DynamicLockManager& manager;
        int region_id;
        LockEntry* entry;

        ScopedRegionLock(DynamicLockManager& mgr, int id, LockEntry* e)
            : manager(mgr), region_id(id), entry(e) {
            entry->mutex.lock();
        }

    public:
        ~ScopedRegionLock() {
            entry->mutex.unlock();
            manager.release(region_id);
        }

        // Disable copy
        ScopedRegionLock(const ScopedRegionLock&) = delete;
        ScopedRegionLock& operator=(const ScopedRegionLock&) = delete;
    };

    /**
     * @brief acquire
     * Acquires a lock for the given region. Blocks if already locked.
     * Returns an RAII object that releases the lock on destruction.
     */
    std::unique_ptr<ScopedRegionLock> acquire(int region_id) {
        Shard& shard = get_shard(region_id);
        LockEntry* entry = nullptr;

        {
            std::lock_guard<std::mutex> lock(shard.shard_mutex);
            auto it = shard.locks.find(region_id);
            if (it == shard.locks.end()) {
                entry = new LockEntry();
                shard.locks[region_id] = entry;
            } else {
                entry = it->second;
            }
            entry->ref_count++;
        }

        return std::unique_ptr<ScopedRegionLock>(new ScopedRegionLock(*this, region_id, entry));
    }

private:
    void release(int region_id) {
        Shard& shard = get_shard(region_id);
        std::lock_guard<std::mutex> lock(shard.shard_mutex);

        auto it = shard.locks.find(region_id);
        if (it != shard.locks.end()) {
            LockEntry* entry = it->second;
            entry->ref_count--;
            if (entry->ref_count == 0) {
                shard.locks.erase(it);
                delete entry;
            }
        }
    }
};

}
}
}
