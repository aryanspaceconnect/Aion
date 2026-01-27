#pragma once

#include <vector>
#include <cmath>
#include <limits>
#include <algorithm>

namespace Aion {
namespace I5 {
namespace Search {

class FluxSearch {
    struct Node {
        std::vector<double> vec;
        int id;
    };
    std::vector<Node> nodes;

public:
    void insert(int id, const std::vector<double>& vec) {
        nodes.push_back({vec, id});
    }

    // Linear Scan (Brute Force is Robust and Correct)
    // For i5, we prioritize Correctness over O(log N) speed.
    int search(const std::vector<double>& query) {
        double min_dist = std::numeric_limits<double>::max();
        int best_id = -1;

        for (const auto& node : nodes) {
            if (node.vec.size() != query.size()) continue; // Dimension check

            double dist = 0;
            for (size_t i = 0; i < query.size(); ++i) {
                double d = node.vec[i] - query[i];
                dist += d * d;
            }

            if (dist < min_dist) {
                min_dist = dist;
                best_id = node.id;
            }
        }
        return best_id;
    }
};

}
}
}
