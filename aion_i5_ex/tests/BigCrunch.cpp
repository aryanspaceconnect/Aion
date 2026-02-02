#include <iostream>
#include <vector>
#include <random>
#include <iomanip>

#include "../src/core/physics/QuantumManifold.hpp"
#include "../src/core/physics/RicciFlowOptimizer.hpp"
#include "../src/core/physics/MaxwellDemon.hpp"

using namespace SpaceConnect;

int main() {
    std::cout << "=== AION i5 EX v2: THE BIG CRUNCH EXPERIMENT ===" << std::endl;
    std::cout << "Substrate: Quantum Hilbert Space (Complex)" << std::endl;
    std::cout << "Process:   Ricci Flow Optimization" << std::endl;

    // 1. Initialize
    Physics::QuantumManifold multiverse(10); // 10 Dimensions
    Physics::RicciFlowOptimizer flow(multiverse);
    Physics::MaxwellDemon demon;

    std::mt19937 gen(1337);
    std::uniform_real_distribution<double> dist(0.0, 1.0);

    // 2. Inject Matter (Data)
    // We attempt to inject 1000 particles. Demon filters them.
    int accepted = 0;
    int rejected = 0;

    std::cout << "\n[Phase 1] Injection..." << std::endl;
    for (int i = 0; i < 1000; ++i) {
        std::vector<double> raw(10);
        for(int j=0; j<10; ++j) raw[j] = dist(gen);

        // Create artificial structure (Signal) vs Noise
        if (i % 2 == 0) {
            // Signal: Highly peaked
            raw[0] += 5.0;
        } else {
            // Noise: Flat distribution (High entropy)
        }

        if (demon.inspect(raw)) {
            multiverse.inject_data(raw);
            accepted++;
        } else {
            rejected++;
        }
    }
    std::cout << "  > Accepted: " << accepted << " (Cold/Signal)" << std::endl;
    std::cout << "  > Rejected: " << rejected << " (Hot/Noise)" << std::endl;

    // 3. Measure Initial State
    double initial_H = multiverse.measure_system_entropy();
    std::cout << "\n[Phase 2] Initial State Measurement" << std::endl;
    std::cout << "  > Von Neumann Entropy: " << initial_H << std::endl;

    // 4. The Big Crunch (Ricci Flow)
    std::cout << "\n[Phase 3] The Big Crunch (Ricci Flow)..." << std::endl;
    flow.evolve(50); // 50 Epochs of geometric evolution

    // 5. Measure Final State
    double final_H = multiverse.measure_system_entropy();
    std::cout << "\n[Phase 4] Final State Measurement" << std::endl;
    std::cout << "  > Von Neumann Entropy: " << final_H << std::endl;

    double delta = initial_H - final_H;
    std::cout << "  > Entropy Reduction:   " << delta << std::endl;

    if (delta > 0) {
        std::cout << "\n[SUCCESS] The Universe has crystallized. Knowledge structure emerged." << std::endl;
    } else {
        std::cout << "\n[FAILURE] Heat Death. Entropy increased." << std::endl;
    }

    return 0;
}
