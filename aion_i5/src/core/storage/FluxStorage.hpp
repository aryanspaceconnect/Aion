#pragma once

#include <string>
#include <mutex>
#include <fstream>
#include <vector>
#include <iostream>
#include <shared_mutex>
#include <fcntl.h>
#include <unistd.h>
#include <memory>
#include "../scheduler/FluxScheduler.hpp"

namespace Aion {
namespace I5 {
namespace Storage {

class FluxWAL {
    std::mutex wal_mutex;
    int fd;
public:
    FluxWAL() {
        fd = open("flux.wal", O_WRONLY | O_CREAT | O_APPEND, 0666);
    }
    ~FluxWAL() { close(fd); }

    void append(uint64_t page_id, const void* data, size_t size) {
        std::lock_guard<std::mutex> lock(wal_mutex);
        // Header
        write(fd, &page_id, sizeof(page_id));
        write(fd, data, size);
        fsync(fd);
    }
};

class FluxBlockManager {
    std::string base_path;
    FluxWAL wal;

    // Cache-aligned lock to prevent false sharing
    struct alignas(64) RegionLock {
        std::mutex m;
    };

    // Dynamic array of locks
    std::unique_ptr<RegionLock[]> region_locks;
    size_t lock_mask;

public:
    // Concurrency hint defaults to 1024 for high scalability
    FluxBlockManager(const std::string& path, size_t concurrency_hint = 1024) : base_path(path) {
        // Calculate next power of 2 for efficient bitwise masking
        size_t size = 1;
        while (size < concurrency_hint) {
            size <<= 1;
        }

        region_locks = std::make_unique<RegionLock[]>(size);
        lock_mask = size - 1;
    }

    void write_page(int region, uint64_t page, const void* data, Scheduler::FluxScheduler* sched) {
        // 1. Write Ahead Log (Sync)
        wal.append(page, data, 4096);

        // 2. Async Disk Write
        sched->async_io([this, region, page, data](){
            // Lock specific region using bitwise mask
            size_t idx = static_cast<size_t>(region) & lock_mask;
            std::lock_guard<std::mutex> lock(region_locks[idx].m);

            std::string file = base_path + "/region_" + std::to_string(region) + ".bin";
            int fd = open(file.c_str(), O_WRONLY | O_CREAT, 0666);
            if (fd >= 0) {
                pwrite(fd, data, 4096, page * 4096);
                close(fd);
            }
        });
    }
};

}
}
}
