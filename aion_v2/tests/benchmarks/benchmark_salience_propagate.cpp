#include <iostream>
#include <chrono>
#include <vector>
#include <random>
#include "../../core/include/SalienceGraph.h"

using namespace aion::attention;

int main() {
    SalienceGraph graph;
    const int NUM_NODES = 5000;
    const int NUM_EDGES = 50000;

    // Seed for reproducibility
    std::mt19937 rng(42);
    std::uniform_int_distribution<int> node_dist(0, NUM_NODES - 1);
    std::uniform_real_distribution<double> weight_dist(0.1, 1.0);

    // Setup nodes
    for (int i = 0; i < NUM_NODES; ++i) {
        graph.upsert_node(i, NodeType::CONCEPT, 0.5);
    }

    // Setup edges
    for (int i = 0; i < NUM_EDGES; ++i) {
        NodeID src = node_dist(rng);
        NodeID dst = node_dist(rng);
        if (src != dst) {
            graph.link(src, dst, weight_dist(rng));
        }
    }

    std::cout << "Graph initialized with " << NUM_NODES << " nodes and " << NUM_EDGES << " edges." << std::endl;

    // Warmup
    graph.propagate();

    // Benchmark
    auto start = std::chrono::high_resolution_clock::now();
    int iterations = 100;
    for (int i = 0; i < iterations; ++i) {
        graph.propagate();
    }
    auto end = std::chrono::high_resolution_clock::now();

    std::chrono::duration<double, std::milli> duration = end - start;
    std::cout << "Time taken for " << iterations << " propagations: " << duration.count() << " ms" << std::endl;
    std::cout << "Average time per propagation: " << duration.count() / iterations << " ms" << std::endl;

    return 0;
}
