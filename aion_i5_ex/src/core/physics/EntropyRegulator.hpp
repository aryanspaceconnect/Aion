#pragma once

#include <vector>
#include <string>
#include <iostream>
#include "SemanticSpace.hpp"

namespace SpaceConnect {
namespace Physics {

// Active Inference Agent
class EntropyRegulator {
    SemanticSpace& universe;

public:
    EntropyRegulator(SemanticSpace& s) : universe(s) {}

    // Measure "Surprise" (Total Energy/Stress in the system)
    double measure_global_entropy() {
        double energy = 0;
        const auto& particles = universe.get_universe();

        for (const auto& p : particles) {
            // Kinetic Energy = 0.5 * m * v^2
            double v_sq = 0;
            for (double v : p.velocity.coords) v_sq += v*v;
            energy += 0.5 * p.mass * v_sq;
        }
        return energy;
    }

    // "The Big Bang" - Optimization Loop
    void stabilize(int steps) {
        std::cout << "[EntropyRegulator] Cooling the universe..." << std::endl;
        for (int i = 0; i < steps; ++i) {
            universe.simulate_gravity();
            if (i % 10 == 0) {
                // std::cout << "  > T=" << i << " | Energy=" << measure_global_entropy() << std::endl;
            }
        }
    }
};

}
}
