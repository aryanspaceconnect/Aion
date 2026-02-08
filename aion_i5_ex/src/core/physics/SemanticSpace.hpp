#pragma once

#include <vector>
#include <cmath>
#include <random>
#include <iostream>
#include <algorithm>

namespace SpaceConnect {
namespace Physics {

// High-Dimensional Vector (Position)
struct Vector {
    std::vector<double> coords;

    Vector(int dim) : coords(dim, 0.0) {}

    double distance_sq(const Vector& other) const {
        double sum = 0;
        for(size_t i=0; i<coords.size(); ++i) {
            double d = coords[i] - other.coords[i];
            sum += d*d;
        }
        return sum;
    }

    void add(const Vector& other) {
        for(size_t i=0; i<coords.size(); ++i) coords[i] += other.coords[i];
    }

    void scale(double s) {
        for(size_t i=0; i<coords.size(); ++i) coords[i] *= s;
    }
};

// Data Particle
struct Particle {
    int id;
    Vector position;
    Vector velocity;
    double mass;
    std::string content;

    Particle(int id, int dim, double m, std::string c)
        : id(id), position(dim), velocity(dim), mass(m), content(c) {}
};

/**
 * @brief SemanticSpace
 * The continuous manifold where data lives.
 */
class SemanticSpace {
    std::vector<Particle> particles;
    int dimensions;
    const double G = 0.1; // Gravitational Constant
    const double DT = 0.1; // Time Step

public:
    SemanticSpace(int dim) : dimensions(dim) {}

    void inject_particle(int id, double mass, const std::string& content, const std::vector<double>& embedding) {
        Particle p(id, dimensions, mass, content);
        p.position.coords = embedding;
        particles.push_back(p);
    }

    // The "Engine" of the Universe
    // N-Body Simulation: O(N^2) naive. In production, use Barnes-Hut O(N log N).
    void simulate_gravity() {
        // 1. Calculate Forces
        std::vector<Vector> forces(particles.size(), Vector(dimensions));

        for (size_t i = 0; i < particles.size(); ++i) {
            for (size_t j = i + 1; j < particles.size(); ++j) {
                Particle& p1 = particles[i];
                Particle& p2 = particles[j];

                double dist_sq = p1.position.distance_sq(p2.position);
                if (dist_sq < 0.001) dist_sq = 0.001; // Avoid singularity (softening)

                double f_mag = (G * p1.mass * p2.mass) / dist_sq;

                // Vector direction from 1 to 2
                Vector dir = p2.position;
                for(int k=0; k<dimensions; ++k) dir.coords[k] -= p1.position.coords[k];

                // Normalize
                double dist = std::sqrt(dist_sq);
                dir.scale(1.0 / dist);

                // Apply Force
                Vector f = dir;
                f.scale(f_mag);

                forces[i].add(f);

                // Newton's 3rd Law: Equal and Opposite
                f.scale(-1.0);
                forces[j].add(f);
            }
        }

        // 2. Update Velocity & Position (Verlet Integration)
        for (size_t i = 0; i < particles.size(); ++i) {
            // F = ma -> a = F/m
            Vector acc = forces[i];
            acc.scale(1.0 / particles[i].mass);

            // v = v + a*t
            acc.scale(DT);
            particles[i].velocity.add(acc);

            // Drag / Entropy Cooling (Slow down over time to stabilize clusters)
            particles[i].velocity.scale(0.95);

            // x = x + v*t
            Vector d_pos = particles[i].velocity;
            d_pos.scale(DT);
            particles[i].position.add(d_pos);
        }
    }

    const std::vector<Particle>& get_universe() const {
        return particles;
    }

    std::vector<Particle>& get_universe_mutable() {
        return particles;
    }
};

}
}
