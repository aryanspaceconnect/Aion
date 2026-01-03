#ifndef ALETHEIA_VECTOR_INDEX_H
#define ALETHEIA_VECTOR_INDEX_H

#include <vector>
#include <random>
#include <cmath>
#include <algorithm>
#include <queue>
#include "../../libaion/include/AionMath.h"

namespace aion {
namespace storage {

    // FIRST PRINCIPLES:
    // 1. Small World Phenomenon: 6 degrees of separation.
    // 2. Skip List Logic: Higher layers have fewer nodes, allowing long jumps.

    struct HnswNode {
        uint64_t id;
        std::vector<float> vector;
        std::vector<std::vector<uint32_t>> layers; // layers[level][neighbor_idx]
    };

    class VectorIndex {
    private:
        std::vector<HnswNode> nodes_;
        uint32_t entry_point_;
        int max_level_;
        int M_ = 16; // Neighbors per node
        double level_mult_ = 1 / std::log(1.0 * M_);

    public:
        // insert()
        // search()
    };

} // namespace storage
} // namespace aion

#endif // ALETHEIA_VECTOR_INDEX_H
