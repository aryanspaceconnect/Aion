#include <iostream>
#include <vector>
#include <string>
#include <fcntl.h>
#include <unistd.h>
#include <sys/stat.h>
#include <cstring>
#include <mutex>
#include <map>

namespace Aion {
namespace Aletheia {

// A physical pointer to a location on disk
// 48 bits for Block ID, 16 bits for Region ID
using PageID = uint64_t;

const size_t PAGE_SIZE = 4096; // 4KB Standard Page

class BlockManager {
private:
    std::map<int, int> file_descriptors; // RegionID -> FD
    std::mutex io_mutex;
    std::string base_path;

public:
    BlockManager(const std::string& path = ".") : base_path(path) {}

    ~BlockManager() {
        for(auto& p : file_descriptors) {
            close(p.second);
        }
    }

    // Open or Create a Region File
    void init_region(int region_id) {
        std::lock_guard<std::mutex> lock(io_mutex);
        if (file_descriptors.count(region_id)) return;

        std::string filename = base_path + "/region_" + std::to_string(region_id) + ".bin";

        // O_DIRECT requires aligned buffers, which is complex for a portable demo.
        // We use O_RDWR | O_CREAT. In production, we would add O_DIRECT.
        int fd = open(filename.c_str(), O_RDWR | O_CREAT, 0666);
        if (fd < 0) {
            std::cerr << "[BlockManager] Critical Failure: Cannot open region " << region_id << std::endl;
            return;
        }
        file_descriptors[region_id] = fd;
    }

    // Write a raw 4KB page
    bool write_page(int region_id, uint64_t page_index, const uint8_t* data) {
        std::lock_guard<std::mutex> lock(io_mutex);
        if (!file_descriptors.count(region_id)) init_region(region_id);

        int fd = file_descriptors[region_id];
        off_t offset = page_index * PAGE_SIZE;

        if (pwrite(fd, data, PAGE_SIZE, offset) != PAGE_SIZE) {
            std::cerr << "[BlockManager] Write failed at Region " << region_id << " Page " << page_index << std::endl;
            return false;
        }
        // In "Acid Mode", we would fsync(fd) here.
        // For performance, we let the OS handle scheduling via pdflush,
        // OR we implement our own WAL (Write Ahead Log).
        return true;
    }

    // Read a raw 4KB page
    bool read_page(int region_id, uint64_t page_index, uint8_t* buffer) {
        std::lock_guard<std::mutex> lock(io_mutex);
        if (!file_descriptors.count(region_id)) init_region(region_id);

        int fd = file_descriptors[region_id];
        off_t offset = page_index * PAGE_SIZE;

        ssize_t bytes = pread(fd, buffer, PAGE_SIZE, offset);
        if (bytes != PAGE_SIZE) {
            // Partial read implies uninitialized page or EOF
            std::memset(buffer, 0, PAGE_SIZE);
            return bytes >= 0;
        }
        return true;
    }

    // Allocate a new page at the end of the file
    uint64_t allocate_page(int region_id) {
        std::lock_guard<std::mutex> lock(io_mutex);
        if (!file_descriptors.count(region_id)) init_region(region_id);

        int fd = file_descriptors[region_id];
        off_t size = lseek(fd, 0, SEEK_END);
        return size / PAGE_SIZE;
    }
};

} // namespace Aletheia
} // namespace Aion
