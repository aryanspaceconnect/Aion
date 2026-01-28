#pragma once

#include <vector>
#include <iostream>
#include "QuantumManifold.hpp"

namespace SpaceConnect {
namespace Physics {

class MaxwellDemon {
    // Thresholds
    double max_allowed_entropy = 5.0;

public:
    bool inspect(const std::vector<double>& raw_data) {
        // Calculate Entropy of the data itself
        double sum = 0;
        double entropy = 0;
        for (double x : raw_data) sum += std::abs(x);
        if (sum < 0.001) return false; // Reject void

        for (double x : raw_data) {
            double p = std::abs(x) / sum;
            if (p > 0) entropy -= p * std::log(p);
        }

        // Demon Logic:
        // High Entropy = Noise = Hot. Reject.
        // Low Entropy = Signal = Cold. Accept.
        if (entropy > max_allowed_entropy) {
            // std::cout << "[Demon] Rejected HOT particle (H=" << entropy << ")" << std::endl;
            return false;
        }
        return true;
    }
};

}
}
