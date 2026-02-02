#include <iostream>
#include <vector>
#include <chrono>
#include <random>
#include "../../src/core/physics/SemanticSpace.hpp"

using namespace SpaceConnect::Physics;

void test_blackhole() {
    std::cout << "[T01] Black Hole Collapse (Scalability)..." << std::endl;
    SemanticSpace space(3);

    // Inject 10,000 particles (1M is too slow for naive N^2 in sandbox)
    // 10k * 10k = 100M interactions per step.
    int N = 5000;
    std::cout << "  > Injecting " << N << " particles..." << std::endl;

    for(int i=0; i<N; ++i) {
        space.inject_particle(i, 1.0, "Data", { (double)i, (double)i, (double)i });
    }

    auto start = std::chrono::high_resolution_clock::now();
    space.simulate_gravity(); // 1 step
    auto end = std::chrono::high_resolution_clock::now();

    auto ms = std::chrono::duration_cast<std::chrono::milliseconds>(end - start).count();
    std::cout << "  > Time for 1 step: " << ms << "ms" << std::endl;

    if (ms > 5000) {
        std::cerr << "[CRITIQUE] Gravity is too slow. O(N^2) confirmed." << std::endl;
    }
}

int main() {
    test_blackhole();
    return 0;
}
