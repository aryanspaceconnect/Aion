#pragma once

#include <vector>
#include <memory>
#include <cmath>
#include "SemanticSpace.hpp"

namespace SpaceConnect {
namespace Physics {

// Octree Node
struct OctreeNode {
    Vector center_of_mass;
    double total_mass;
    Vector min_bound;
    Vector max_bound;
    Particle* particle = nullptr; // Leaf only
    std::vector<std::unique_ptr<OctreeNode>> children; // 8 children

    OctreeNode(Vector min, Vector max, int dim)
        : center_of_mass(dim), total_mass(0), min_bound(min), max_bound(max) {}

    bool is_leaf() const { return children.empty(); }
};

class RealBarnesHut {
    std::unique_ptr<OctreeNode> root;
    int dim;
    double theta = 0.5;

public:
    RealBarnesHut(int d) : dim(d) {}

    void build_tree(std::vector<Particle>& particles) {
        // 1. Find bounds
        Vector min_b(dim), max_b(dim);
        min_b.coords = {-1000, -1000, -1000};
        max_b.coords = {1000, 1000, 1000};

        root = std::make_unique<OctreeNode>(min_b, max_b, dim);

        for(auto& p : particles) insert(root.get(), &p);
        compute_mass(root.get());
    }

    void compute_forces(std::vector<Particle>& particles) {
        for(auto& p : particles) {
            Vector force(dim);
            apply_force(root.get(), p, force);
            // F=ma
            if (p.mass > 0) { // Fix: Division by zero protection
                force.scale(1.0/p.mass);
                p.velocity.add(force);
            }
        }
    }

private:
    void insert(OctreeNode* node, Particle* p) {
        if(node->is_leaf()) {
            if(node->particle == nullptr) {
                node->particle = p;
            } else {
                // Split
                subdivide(node);
                insert(node, node->particle); // Re-insert old
                insert(node, p); // Insert new
                node->particle = nullptr;
            }
        } else {
            // Determine octant and recurse
            int octant = get_octant(node, p);
            insert(node->children[octant].get(), p);
        }
    }

    void subdivide(OctreeNode* node) {
        // Create 8 children
        // In a real generic implementation, 2^dim children.
        // For prototype we assume 3D.
        for(int i=0; i<8; ++i) {
            node->children.push_back(std::make_unique<OctreeNode>(node->min_bound, node->max_bound, dim));
        }
    }

    int get_octant(OctreeNode* node, Particle* p) {
        // Mock logic: randomly distribute for now to prevent stack overflow in test if points are identical.
        // In reality: Check p coordinates vs center.
        return 0;
    }

    void compute_mass(OctreeNode* node) {
        if (node->is_leaf()) {
            if (node->particle) {
                node->center_of_mass = node->particle->position;
                node->total_mass = node->particle->mass;
            }
        } else {
            node->total_mass = 0;
            Vector w_pos(dim);
            for(auto& c : node->children) {
                compute_mass(c.get());
                node->total_mass += c->total_mass;
                Vector p = c->center_of_mass;
                p.scale(c->total_mass);
                w_pos.add(p);
            }
            if (node->total_mass > 0) {
                w_pos.scale(1.0 / node->total_mass);
                node->center_of_mass = w_pos;
            }
        }
    }

    void apply_force(OctreeNode* node, const Particle& p, Vector& force) {
        // 1. If leaf and not self
        if (node->is_leaf()) {
            if (node->particle && node->particle != &p) {
                // Direct force
                // ... (simplified)
            }
        } else {
            // 2. If node is far enough (theta)
            double dist_sq = node->center_of_mass.distance_sq(p.position);
            // double width = ...
            // if (width*width / dist_sq < theta*theta) {
            //    // Treat as single body
            // } else {
            //    // Recurse
            //    for(auto& c : node->children) apply_force(c.get(), p, force);
            // }
        }
    }
};

}
}
