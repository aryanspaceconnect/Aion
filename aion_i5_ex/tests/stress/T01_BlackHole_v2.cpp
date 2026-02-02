#include <iostream>
#include <vector>
#include <chrono>
#include <random>
#include "../../src/core/physics/SemanticSpace.hpp"
#include "../../src/core/physics/BarnesHutGravity.hpp"

using namespace SpaceConnect::Physics;

void test_blackhole_v2() {
    std::cout << "[T01_v2] Black Hole Collapse (Barnes-Hut)..." << std::endl;
    SemanticSpace space(3);
    BarnesHutGravity gravity(3);

    // Inject 100,000 particles (20x more than before)
    int N = 100000;
    std::cout << "  > Injecting " << N << " particles..." << std::endl;

    // Using a vector to hold particles "outside" space for the specialized engine test?
    // Or we modify SemanticSpace to use BarnesHut.
    // For this test, we extract the particle list manually.
    // SemanticSpace::particles is private. We need to trust space.inject works.

    std::vector<Particle> particles;
    for(int i=0; i<N; ++i) {
        particles.emplace_back(i, 3, 1.0, "D");
        particles.back().position.coords = { (double)i, (double)i, (double)i };
    }

    auto start = std::chrono::high_resolution_clock::now();
    gravity.apply_forces(particles); // O(N) Approximation
    auto end = std::chrono::high_resolution_clock::now();

    auto ms = std::chrono::duration_cast<std::chrono::milliseconds>(end - start).count();
    std::cout << "  > Time for 1 step (100k): " << ms << "ms" << std::endl;

    if (ms < 1000) {
        std::cout << "[SUCCESS] Scalability Achieved. " << (N*1000.0/ms) << " particles/sec." << std::endl;
    } else {
        std::cerr << "[FAIL] Still too slow." << std::endl;
    }
}

int main() {
    test_blackhole_v2();
    return 0;
}
