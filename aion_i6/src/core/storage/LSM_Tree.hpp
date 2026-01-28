#pragma once

#include <map>
#include <string>
#include <vector>
#include <mutex>
#include <fstream>
#include <iostream>

namespace Aion {
namespace I6 {
namespace Storage {

/**
 * @brief LSM_Tree (Log-Structured Merge Tree)
 * Industrial Storage Engine.
 *
 * Architecture:
 * 1. Writes -> MemTable (RAM, Skiplist/Map).
 * 2. MemTable Full -> Flush to SSTable (Disk, Sorted String Table).
 * 3. Reads -> Check MemTable, then check SSTables.
 *
 * Replaces: The "ChronoGraph" In-Memory Map.
 */
class LSM_Tree {
    static const size_t MEMTABLE_LIMIT = 4 * 1024 * 1024; // 4MB Flush Limit

    // MemTable
    std::map<int, std::string> memtable;
    std::mutex mem_mutex;
    size_t mem_size = 0;

    // SSTables (File Paths)
    std::vector<std::string> sstables;
    std::mutex sst_mutex;

public:
    void put(int key, const std::string& value) {
        std::lock_guard<std::mutex> lock(mem_mutex);
        memtable[key] = value;
        mem_size += sizeof(key) + value.size();

        if (mem_size >= MEMTABLE_LIMIT) {
            flush_unsafe();
        }
    }

    std::string get(int key) {
        // 1. Check MemTable
        {
            std::lock_guard<std::mutex> lock(mem_mutex);
            if (memtable.count(key)) return memtable[key];
        }

        // 2. Check SSTables (Reverse order - newest first)
        std::lock_guard<std::mutex> lock(sst_mutex);
        for (auto it = sstables.rbegin(); it != sstables.rend(); ++it) {
            std::string val = search_sstable(*it, key);
            if (!val.empty()) return val;
        }

        return "";
    }

private:
    void flush_unsafe() {
        std::string filename = "sstable_" + std::to_string(sstables.size()) + ".dat";
        std::ofstream out(filename, std::ios::binary);

        // Write Sorted Key-Value Pairs
        for (const auto& [k, v] : memtable) {
            size_t v_len = v.size();
            out.write((char*)&k, sizeof(k));
            out.write((char*)&v_len, sizeof(v_len));
            out.write(v.data(), v_len);
        }
        out.close();

        {
            std::lock_guard<std::mutex> lock(sst_mutex);
            sstables.push_back(filename);
        }

        memtable.clear();
        mem_size = 0;
        // std::cout << "[LSM] Flushed to " << filename << std::endl;
    }

    std::string search_sstable(const std::string& filename, int key) {
        std::ifstream in(filename, std::ios::binary);
        if (!in.good()) return "";

        while (in.peek() != EOF) {
            int k;
            size_t len;
            in.read((char*)&k, sizeof(k));
            in.read((char*)&len, sizeof(len));

            if (k == key) {
                std::string val(len, 0);
                in.read(val.data(), len);
                return val;
            } else {
                // Skip value
                in.seekg(len, std::ios::cur);
            }
        }
        return "";
    }
};

}
}
}
