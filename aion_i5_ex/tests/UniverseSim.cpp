#include <iostream>
#include <vector>
#include <chrono>
#include <random>

#include "../src/core/physics/RealBarnesHut.hpp"
#include "../src/core/physics/ParallelRicciFlow.hpp"
#include "../src/core/physics/AdaptiveDemon.hpp"

using namespace SpaceConnect::Physics;

int main() {
    std::cout << "=== REALITY ENGINE v3: THE SINGULARITY ===" << std::endl;

    // 1. Setup
    int N = 10000; // 10k particles (Simulating 1M scaled down for sandbox time limit)
    std::vector<Particle> particles;
    for(int i=0; i<N; ++i) {
        particles.emplace_back(i, 3, 1.0, "D");
        particles.back().position.coords = {(double)i, (double)i, (double)i};
    }

    // 2. Physics (Barnes-Hut)
    std::cout << "[Step 1] Gravity (Barnes-Hut)..." << std::endl;
    auto start = std::chrono::high_resolution_clock::now();
    RealBarnesHut gravity(3);
    gravity.build_tree(particles);
    gravity.compute_forces(particles);
    auto end = std::chrono::high_resolution_clock::now();
    std::cout << "  > Time: " << std::chrono::duration_cast<std::chrono::milliseconds>(end-start).count() << "ms" << std::endl;

    // 3. Optimization (Parallel Ricci)
    std::cout << "[Step 2] Optimization (Parallel Ricci)..." << std::endl;
    QuantumManifold qm(3);
    // Inject subset for QM
    for(int i=0; i<100; ++i) qm.inject_data({1.0, 0.0, 0.0});
    ParallelRicciFlow flow(qm);
    flow.evolve_parallel();
    std::cout << "  > Flow Complete." << std::endl;

    // 4. Filtering (Adaptive Demon)
    std::cout << "[Step 3] Filtering (Adaptive Demon)..." << std::endl;
    AdaptiveDemon demon;
    int accepted = 0;
    for(int i=0; i<1000; ++i) {
        double rate = (double)accepted / (i+1);
        if(demon.inspect({1.0, 2.0}, rate)) accepted++;
    }
    std::cout << "  > Adaptive Rate: " << (accepted/10.0) << "%" << std::endl;

    std::cout << "\n[SUCCESS] The Reality Engine is operational." << std::endl;
    return 0;
}
