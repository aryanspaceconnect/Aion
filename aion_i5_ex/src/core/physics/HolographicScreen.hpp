#pragma once

#include <vector>
#include <cmath>

namespace SpaceConnect {
namespace Physics {

class HolographicScreen {
    int input_dim;
    int screen_dim = 2; // Project to 2D surface

public:
    HolographicScreen(int in) : input_dim(in) {}

    // Stereographic Projection (or t-SNE style)
    // Map R^N -> S^2 (Sphere)
    std::vector<double> project(const std::vector<double>& high_dim_vec) {
        std::vector<double> low(screen_dim, 0.0);

        // Simple Hashing Projection for speed (Random Projection)
        // Or magnitude based.
        // Let's use Polar coordinates of first 2 dims? Too simple.
        // Random Projection.
        for(size_t i=0; i<high_dim_vec.size(); ++i) {
            low[i % screen_dim] += high_dim_vec[i] * ((i%2==0) ? 1.0 : -1.0);
        }
        return low;
    }
};

}
}
