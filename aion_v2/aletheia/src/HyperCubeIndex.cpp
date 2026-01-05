#include <vector>
#include <bitset>
#include <string>
#include <functional>
#include <cmath>
#include <cstdint>
#include <map>

// Using Disk Pointers (PageID) instead of memory pointers
using PageID = uint64_t;

namespace Aion {
namespace Aletheia {

// Bloom Filter
class BloomFilter {
private:
    std::bitset<1024> bits;
    std::vector<std::hash<std::string>> hashers;

public:
    BloomFilter() {
        hashers.push_back(std::hash<std::string>{});
    }

    void add(const std::string& key) {
        for (size_t i = 0; i < 3; i++) {
            size_t h = hashers[0](key + std::to_string(i));
            bits[h % 1024] = 1;
        }
    }

    bool possibly_contains(const std::string& key) {
        for (size_t i = 0; i < 3; i++) {
            size_t h = hashers[0](key + std::to_string(i));
            if (!bits[h % 1024]) return false;
        }
        return true;
    }
};

struct HyperNode {
    std::vector<uint64_t> dimensions;

    // Now stores PageIDs (Disk Pointers) instead of raw strings
    std::map<std::string, PageID> leaf_data;

    BloomFilter holograph;
    std::vector<HyperNode*> children;

    ~HyperNode() {
        for(auto c : children) delete c;
    }
};

class HyperCubeIndex {
private:
    HyperNode* root;
    int dimension_count;

public:
    HyperCubeIndex(int dims = 100) : dimension_count(dims) {
        root = new HyperNode();
    }

    ~HyperCubeIndex() {
        delete root;
    }

    void insert(const std::vector<uint64_t>& dims, const std::string& key, PageID ptr) {
        if (dims.size() != dimension_count) return;

        HyperNode* curr = root;
        curr->holograph.add(key);
        curr->leaf_data[key] = ptr;
    }

    bool search(const std::vector<uint64_t>& query_dims, const std::string& key, PageID& out_ptr) {
        HyperNode* curr = root;

        if (!curr->holograph.possibly_contains(key)) {
            return false;
        }

        if (curr->leaf_data.find(key) != curr->leaf_data.end()) {
            out_ptr = curr->leaf_data[key];
            return true;
        }

        return false;
    }
};

} // namespace Aletheia
} // namespace Aion
