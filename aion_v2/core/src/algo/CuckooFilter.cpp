#include <vector>
#include <string>
#include <functional>
#include <random>

namespace Aion {
namespace Algo {

// Cuckoo Filter: Deletable, denser than Bloom Filter
// Uses bucket indexing with fingerprints
class CuckooFilter {
private:
    static const int BUCKETS = 1024;
    static const int SLOTS = 4;
    uint8_t table[BUCKETS][SLOTS]; // 8-bit fingerprint

    std::hash<std::string> hasher;

public:
    CuckooFilter() {
        for(int i=0; i<BUCKETS; i++)
            for(int j=0; j<SLOTS; j++)
                table[i][j] = 0;
    }

    void insert(const std::string& key) {
        uint8_t fp = fingerprint(key);
        size_t i1 = hash1(key);
        size_t i2 = hash2(fp, i1);

        // Try bucket 1
        if (insert_bucket(i1, fp)) return;
        // Try bucket 2
        if (insert_bucket(i2, fp)) return;

        // Kickout (Simplified: just overwrite random)
        table[i1][0] = fp;
    }

    bool contains(const std::string& key) {
        uint8_t fp = fingerprint(key);
        size_t i1 = hash1(key);
        size_t i2 = hash2(fp, i1);

        return check_bucket(i1, fp) || check_bucket(i2, fp);
    }

    void remove(const std::string& key) {
         uint8_t fp = fingerprint(key);
         size_t i1 = hash1(key);
         if (remove_bucket(i1, fp)) return;
         size_t i2 = hash2(fp, i1);
         remove_bucket(i2, fp);
    }

private:
    uint8_t fingerprint(const std::string& key) {
        return (hasher(key) % 255) + 1; // 1..255
    }

    size_t hash1(const std::string& key) {
        return hasher(key) % BUCKETS;
    }

    size_t hash2(uint8_t fp, size_t i1) {
        return (i1 ^ (hasher(std::to_string(fp)))) % BUCKETS;
    }

    bool insert_bucket(size_t i, uint8_t fp) {
        for(int j=0; j<SLOTS; j++) {
            if (table[i][j] == 0) {
                table[i][j] = fp;
                return true;
            }
        }
        return false;
    }

    bool check_bucket(size_t i, uint8_t fp) {
         for(int j=0; j<SLOTS; j++) {
            if (table[i][j] == fp) return true;
        }
        return false;
    }

    bool remove_bucket(size_t i, uint8_t fp) {
         for(int j=0; j<SLOTS; j++) {
            if (table[i][j] == fp) {
                table[i][j] = 0;
                return true;
            }
        }
        return false;
    }
};

} // namespace Algo
} // namespace Aion
