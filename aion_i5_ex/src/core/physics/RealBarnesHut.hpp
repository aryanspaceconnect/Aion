#pragma once

#include <vector>
#include <memory>
#include <cmath>
#include <iostream>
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
    const double G = 0.1; // Gravitational Constant matching SemanticSpace

public:
    RealBarnesHut(int d) : dim(d) {}

    void build_tree(std::vector<Particle>& particles) {
        // 1. Find bounds
        if (particles.empty()) return;

        Vector min_b = particles[0].position;
        Vector max_b = particles[0].position;

        for (const auto& p : particles) {
            for (int k = 0; k < dim; ++k) {
                if (p.position.coords[k] < min_b.coords[k]) min_b.coords[k] = p.position.coords[k];
                if (p.position.coords[k] > max_b.coords[k]) max_b.coords[k] = p.position.coords[k];
            }
        }

        // Add some padding to avoid boundary issues
        for (int k = 0; k < dim; ++k) {
            min_b.coords[k] -= 1.0;
            max_b.coords[k] += 1.0;
        }

        // Make it a cube for simplicity (Barnes-Hut usually assumes cubic cells)
        double max_size = 0;
        for (int k = 0; k < dim; ++k) {
            double size = max_b.coords[k] - min_b.coords[k];
            if (size > max_size) max_size = size;
        }
        for (int k = 0; k < dim; ++k) {
            max_b.coords[k] = min_b.coords[k] + max_size;
        }

        root = std::make_unique<OctreeNode>(min_b, max_b, dim);

        for(auto& p : particles) insert(root.get(), &p);
        compute_mass(root.get());
    }

    void compute_forces(std::vector<Particle>& particles) {
        if (!root) return;
        for(auto& p : particles) {
            Vector force(dim); // Init to 0
            apply_force(root.get(), p, force);
            // F=ma => a=F/m
            // We apply acceleration directly to velocity
            if (p.mass > 0.0001) {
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
                // Prevent infinite recursion if positions are identical
                double d = node->particle->position.distance_sq(p->position);
                if (d < 0.000001) {
                    // Overlapping particles: ignore to avoid stack overflow
                    return;
                }

                subdivide(node);
                Particle* old_p = node->particle;
                node->particle = nullptr;

                insert(node, old_p); // Re-insert old
                insert(node, p); // Insert new
            }
        } else {
            // Determine octant and recurse
            int octant = get_octant(node, p);
            insert(node->children[octant].get(), p);
        }
    }

    void subdivide(OctreeNode* node) {
        Vector center = node->min_bound;
        center.add(node->max_bound);
        center.scale(0.5);

        for(int i=0; i<8; ++i) {
            Vector new_min = node->min_bound;
            Vector new_max = center;

            // i is bitmask: z y x (4 2 1)
            // If bit is set, use HIGH half (center to max), else LOW half (min to center)
            if (i & 1) { new_min.coords[0] = center.coords[0]; new_max.coords[0] = node->max_bound.coords[0]; } // x high
            else       { new_max.coords[0] = center.coords[0]; } // x low

            if (i & 2) { new_min.coords[1] = center.coords[1]; new_max.coords[1] = node->max_bound.coords[1]; } // y high
            else       { new_max.coords[1] = center.coords[1]; } // y low

            if (i & 4) { new_min.coords[2] = center.coords[2]; new_max.coords[2] = node->max_bound.coords[2]; } // z high
            else       { new_max.coords[2] = center.coords[2]; } // z low

            node->children.push_back(std::make_unique<OctreeNode>(new_min, new_max, dim));
        }
    }

    int get_octant(OctreeNode* node, Particle* p) {
        int octant = 0;
        Vector center = node->min_bound;
        center.add(node->max_bound);
        center.scale(0.5);

        if (p->position.coords[0] >= center.coords[0]) octant |= 1;
        if (p->position.coords[1] >= center.coords[1]) octant |= 2;
        if (p->position.coords[2] >= center.coords[2]) octant |= 4;
        return octant;
    }

    void compute_mass(OctreeNode* node) {
        if (node->is_leaf()) {
            if (node->particle) {
                node->center_of_mass = node->particle->position;
                node->total_mass = node->particle->mass;
            } else {
                node->total_mass = 0;
                node->center_of_mass = Vector(dim); // 0
            }
        } else {
            node->total_mass = 0;
            Vector w_pos(dim); // Weighted position accumulator

            for(auto& c : node->children) {
                compute_mass(c.get());
                node->total_mass += c->total_mass;

                // Add c.COM * c.Mass
                Vector term = c->center_of_mass;
                term.scale(c->total_mass);
                w_pos.add(term);
            }

            if (node->total_mass > 0) {
                w_pos.scale(1.0 / node->total_mass);
                node->center_of_mass = w_pos;
            } else {
                 node->center_of_mass = Vector(dim); // 0
            }
        }
    }

    void apply_force(OctreeNode* node, const Particle& p, Vector& force) {
        // Calculate distance between p and node's COM
        double dist_sq = node->center_of_mass.distance_sq(p.position);
        double dist = std::sqrt(dist_sq);
        double s = node->max_bound.coords[0] - node->min_bound.coords[0]; // Side length

        // If leaf, calculate direct force if not self
        if (node->is_leaf()) {
            if (node->particle && node->particle != &p) {
                 calculate_direct_force(node->center_of_mass, node->total_mass, p, force, dist_sq, dist);
            }
        } else {
            // Barnes-Hut criterion: s / d < theta
            if (node->total_mass > 0) { // Only if node has mass
                 if (dist > 0 && (s / dist < theta)) {
                     // Treat as single body
                     calculate_direct_force(node->center_of_mass, node->total_mass, p, force, dist_sq, dist);
                 } else {
                     // Recurse
                     for(auto& c : node->children) apply_force(c.get(), p, force);
                 }
            }
        }
    }

    void calculate_direct_force(const Vector& pos, double mass, const Particle& p, Vector& force, double dist_sq, double dist) {
        if (dist_sq < 0.001) dist_sq = 0.001; // Softening
        // F = G * m1 * m2 / r^2
        double f_mag = (G * p.mass * mass) / dist_sq;

        // Direction: from p to pos
        Vector dir = pos; // Target position
        // Subtract p.position manually
        for(int k=0; k<dim; ++k) dir.coords[k] -= p.position.coords[k];

        // Normalize
        if (dist < 0.0001) dist = 0.0001;
        dir.scale(1.0 / dist);

        // Apply magnitude
        dir.scale(f_mag);

        force.add(dir);
    }
};

}
}
