#include <vector>
#include <bitset>
#include <string>
#include <functional>
#include <cmath>
#include <cstdint>
#include <map>
#include <iostream>

#include "../../core/src/algo/CuckooFilter.cpp" // NEW

using PageID = uint64_t;

namespace Aion {
namespace Aletheia {

struct HyperNode {
    std::vector<uint64_t> dimensions;
    std::map<std::string, PageID> leaf_data;

    // MATH FORTIFICATION 3: CUCKOO FILTER
    // Replaces BloomFilter for better density and deletion support
    Algo::CuckooFilter holograph;

    std::vector<HyperNode*> children;
    uint32_t checksum;

    ~HyperNode() {
        for(auto c : children) delete c;
    }

    void update_checksum() {
        checksum = 0;
        for(auto d : dimensions) checksum ^= (uint32_t)d;
        checksum ^= (uint32_t)leaf_data.size();
    }

    bool verify_checksum() {
        uint32_t c = 0;
        for(auto d : dimensions) c ^= (uint32_t)d;
        c ^= (uint32_t)leaf_data.size();
        return c == checksum;
    }
};

class HyperCubeIndex {
private:
    HyperNode* root;
    int dimension_count;

public:
    HyperCubeIndex(int dims = 100) : dimension_count(dims) {
        root = new HyperNode();
        root->update_checksum();
    }

    ~HyperCubeIndex() {
        delete root;
    }

    void insert(const std::vector<uint64_t>& dims, const std::string& key, PageID ptr) {
        if (key.size() > 256) return;
        if (dims.size() != dimension_count) return;

        HyperNode* curr = root;
        if (!curr->verify_checksum()) return;

        curr->holograph.insert(key); // Updated to Cuckoo
        curr->leaf_data[key] = ptr;

        curr->update_checksum();
    }

    bool search(const std::vector<uint64_t>& query_dims, const std::string& key, PageID& out_ptr) {
        HyperNode* curr = root;
        if (!curr->verify_checksum()) return false;
        if (!curr->holograph.contains(key)) return false;

        if (curr->leaf_data.find(key) != curr->leaf_data.end()) {
            out_ptr = curr->leaf_data[key];
            return true;
        }
        return false;
    }
};

} // namespace Aletheia
} // namespace Aion
