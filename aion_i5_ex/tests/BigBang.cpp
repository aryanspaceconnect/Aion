#include <iostream>
#include <vector>
#include <string>
#include <random>
#include <iomanip>

#include "../src/core/physics/SemanticSpace.hpp"
#include "../src/core/physics/EntropyRegulator.hpp"
#include "../src/core/physics/BarnesHutGravity.hpp"
#include "../src/interface/Telescope.hpp"
#include <cmath> // For sqrt

using namespace SpaceConnect;

// Helper to generate random embeddings
std::vector<double> random_vec(int dim, int seed) {
    std::mt19937 gen(seed);
    std::uniform_real_distribution<double> d(-10.0, 10.0);
    std::vector<double> v(dim);
    for(int i=0; i<dim; ++i) v[i] = d(gen);
    return v;
}

int main() {
    std::cout << "=== AION i5 EX: THE BIG BANG EXPERIMENT ===" << std::endl;
    std::cout << "Identity: Jules, CTO SpaceConnect" << std::endl;
    std::cout << "Mission: Confirm Emergent Semantic Gravity" << std::endl;

    // 1. Creation
    Physics::SemanticSpace universe(3); // 3D for visualization simplicity
    Physics::EntropyRegulator cosmos(universe);
    Interface::Telescope telescope(universe);

    // 2. Inflation (Inject Data)
    std::cout << "\n[Phase 1] Inflation: Injecting 100 Particles..." << std::endl;

    // Cluster 1: Tech (High Mass) at (5,5,5)
    universe.inject_particle(1, 100.0, "Artificial Intelligence", {5.0, 5.0, 5.0});
    universe.inject_particle(2, 10.0, "Machine Learning", {5.2, 4.8, 5.1}); // Close
    universe.inject_particle(3, 5.0, "Python Script", {5.5, 5.5, 5.5});

    // Cluster 2: Biology (High Mass) at (-5,-5,-5)
    universe.inject_particle(4, 100.0, "Genetics", {-5.0, -5.0, -5.0});
    universe.inject_particle(5, 10.0, "DNA Sequencing", {-5.1, -4.9, -5.2});

    // Noise (Low Mass) scattered
    for(int i=0; i<95; ++i) {
        universe.inject_particle(100+i, 1.0, "Noise_"+std::to_string(i), random_vec(3, i));
    }

    // 3. Stabilization (Physics Engine)
    std::cout << "[Phase 2] Thermodynamics: Cooling the Universe..." << std::endl;
    double initial_energy = cosmos.measure_global_entropy();
    cosmos.stabilize(100); // Run 100 ticks
    double final_energy = cosmos.measure_global_entropy();

    std::cout << "  > Initial Energy: " << initial_energy << std::endl;
    std::cout << "  > Final Energy:   " << final_energy << std::endl;
    std::cout << "  > Entropy Delta:  " << (final_energy - initial_energy) << " (Negative means cooling)" << std::endl;

    // 4. Observation (Query)
    std::cout << "\n[Phase 3] Observation: Pointing Telescope at 'Tech' Sector (5,5,5)..." << std::endl;
    auto view = telescope.observe({5.0, 5.0, 5.0}, 2.0); // Radius 2.0

    std::cout << "\n  ID | Mass  | Dist  | Content" << std::endl;
    std::cout << "  -----------------------------------" << std::endl;
    for(const auto& obj : view) {
        std::cout << "  " << std::setw(2) << obj.id << " | "
                  << std::setw(5) << obj.mass << " | "
                  << std::setw(5) << std::setprecision(2) << obj.distance_from_query << " | "
                  << obj.content << std::endl;
    }

    if (view.size() >= 3 && view[0].content == "Artificial Intelligence") {
        std::cout << "\n[SUCCESS] Gravity has organized the information. The 'Tech' cluster formed." << std::endl;
    } else {
        std::cout << "\n[FAILURE] Entropy prevailed. No order found." << std::endl;
    }

    return 0;
}
