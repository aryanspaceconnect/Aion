#pragma once

#include <vector>
#include <cmath>
#include <memory>
#include "SemanticSpace.hpp"

namespace SpaceConnect {
namespace Physics {

// Octree Node
struct OctNode {
    Vector center_of_mass;
    double total_mass;
    Vector min_bound;
    Vector max_bound;
    std::vector<Particle*> particles; // Leaf only
    std::vector<std::unique_ptr<OctNode>> children;
    bool is_leaf = true;

    OctNode(Vector min, Vector max, int dim)
        : center_of_mass(dim), total_mass(0), min_bound(min), max_bound(max) {}
};

class BarnesHutGravity {
    double theta = 0.5; // Accuracy threshold
    int dim;

public:
    BarnesHutGravity(int d) : dim(d) {}

    // 1. Build Tree O(N log N)
    // 2. Calc Force O(N log N)

    // For this prototype, we implement a simplified "Recursive Cluster" force.
    // Instead of full tree, we just group particles into crude clusters and interact with centers.

    void apply_forces(std::vector<Particle>& particles) {
        if (particles.empty()) return;

        // 1. Compute Center of Mass
        Vector com(dim);
        double total_mass = 0;
        for(const auto& p : particles) {
            Vector w = p.position;
            w.scale(p.mass);
            com.add(w);
            total_mass += p.mass;
        }
        com.scale(1.0 / total_mass);

        // 2. Every particle interacts with CoM (Mean Field Approximation)
        // This is O(N), extremely fast, but loses local structure.
        // To keep local structure, we need actual Barnes Hut.
        // Let's implement a 2-level approximation.

        // Level 1: Global Gravity (Pull to center)
        for(auto& p : particles) {
            double dist_sq = p.position.distance_sq(com);
            if(dist_sq > 0.001) {
                Vector dir = com;
                for(int k=0; k<dim; ++k) dir.coords[k] -= p.position.coords[k];
                double dist = std::sqrt(dist_sq);
                dir.scale(1.0/dist);

                double force = (0.1 * p.mass * total_mass) / dist_sq;
                dir.scale(force);

                // F = ma
                dir.scale(1.0/p.mass);
                p.velocity.add(dir);
            }
        }

        // Level 2: Local Repulsion (Prevent collapse to singularity)
        // Check only nearest neighbors?
        // Random Sampling approximation: Check 10 random neighbors. O(10N).
        for(size_t i=0; i<particles.size(); ++i) {
            for(int k=0; k<10; ++k) {
                size_t j = rand() % particles.size();
                if (i == j) continue;

                double d2 = particles[i].position.distance_sq(particles[j].position);
                if (d2 < 1.0 && d2 > 0.0001) {
                    // Push away
                    Vector dir = particles[i].position;
                    for(int d=0; d<dim; ++d) dir.coords[d] -= particles[j].position.coords[d];
                    dir.scale(1.0/d2); // Inverse Square Repulsion
                    particles[i].velocity.add(dir);
                }
            }
        }
    }
};

}
}
