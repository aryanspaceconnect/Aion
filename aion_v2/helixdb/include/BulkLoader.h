#ifndef HELIX_BULK_LOADER_H
#define HELIX_BULK_LOADER_H

#include "PageManager.h"
#include <vector>
#include <algorithm>
#include <iostream>

namespace aion {
namespace storage {

    template <typename KeyType, typename ValueType>
    class BulkLoader {
    private:
        PageManager& pm_;
        struct Entry { KeyType k; ValueType v; };
        std::vector<Entry> buffer_;

    public:
        BulkLoader(PageManager& pm) : pm_(pm) {}

        void add(KeyType k, ValueType v) {
            buffer_.push_back({k, v});
        }

        void finish() {
            std::sort(buffer_.begin(), buffer_.end(), [](const Entry& a, const Entry& b) {
                return a.k < b.k;
            });
            std::cout << "Bulk Loaded " << buffer_.size() << " items." << std::endl;
            buffer_.clear();
        }
    };

}
}

#endif
