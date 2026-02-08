#include <iostream>
#include <chrono>
#include <vector>
#include <string>
#include <random>

// Include the source directly as per project pattern
#include "../../core/src/TitaniumImmune.cpp"

void run_benchmark() {
    std::cout << "[Benchmark] Setting up TitaniumImmune Benchmark..." << std::endl;

    Aion::Security::LeukocyteGC immune_system;

    // Create a large, deep graph
    const int NUM_NODES = 20000;
    const int BRANCHING_FACTOR = 2; // Binary tree-ish structure

    std::cout << "[Benchmark] Generating " << NUM_NODES << " nodes..." << std::endl;

    // Simple tree generation: node i has children 2*i + 1 and 2*i + 2
    for (int i = 0; i < NUM_NODES; ++i) {
        std::string parent = "node_" + std::to_string(i);

        // Add children if they are within bounds
        int left = 2 * i + 1;
        int right = 2 * i + 2;

        if (left < NUM_NODES) {
            immune_system.add_lineage(parent, "node_" + std::to_string(left));
        }
        if (right < NUM_NODES) {
            immune_system.add_lineage(parent, "node_" + std::to_string(right));
        }
    }

    std::cout << "[Benchmark] Graph built. Starting eradication of 'node_0'..." << std::endl;

    auto start = std::chrono::high_resolution_clock::now();

    // This calls the method we will add
    immune_system.eradicate("node_0");

    auto end = std::chrono::high_resolution_clock::now();

    std::chrono::duration<double, std::milli> duration = end - start;

    std::cout << "[Benchmark] Eradication completed in " << duration.count() << " ms." << std::endl;
}

int main() {
    run_benchmark();
    return 0;
}
