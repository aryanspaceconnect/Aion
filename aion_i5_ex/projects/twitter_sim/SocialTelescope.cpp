#include <iostream>
#include <vector>
#include <string>
#include <fstream>
#include <sstream>
#include <iomanip>

#include "../../src/interface/Telescope.hpp"
#include "../../src/core/physics/SemanticSpace.hpp"

using namespace SpaceConnect;

// Reconstruct Universe from file
void load_universe(Physics::SemanticSpace& space) {
    std::ifstream in("twitter_gravity.dat");
    if (!in.good()) {
        std::cerr << "Error: Run TwitterUniverse first." << std::endl;
        return;
    }

    int id;
    double mass, x, y, z;
    while (in >> id >> mass >> x >> y >> z) {
        space.inject_particle(id, mass, "User_"+std::to_string(id), {x,y,z});
    }
}

int main() {
    std::cout << "=== SOCIAL TELESCOPE: OBSERVING THE TWITTERVERSE ===" << std::endl;

    Physics::SemanticSpace universe(3);
    load_universe(universe);
    Interface::Telescope telescope(universe);

    std::cout << "Total Particles Loaded: " << universe.get_universe().size() << std::endl;

    // Query
    std::cout << "\n[Query] Pointing Telescope at 'Tech Sector' (Coordinates 5, 5, 5)..." << std::endl;
    std::cout << "Scanning for High Mass Objects (Influencers)..." << std::endl;

    auto view = telescope.observe({5.0, 5.0, 5.0}, 3.0); // Radius 3

    std::cout << "\n  Rank | ID       | Mass (Clout) | Distance | Handle" << std::endl;
    std::cout << "  ----------------------------------------------------" << std::endl;

    int count = 0;
    for(const auto& obj : view) {
        if (count++ >= 10) break; // Top 10
        std::cout << "  " << std::setw(4) << count << " | "
                  << std::setw(8) << obj.id << " | "
                  << std::setw(12) << obj.mass << " | "
                  << std::setw(8) << std::setprecision(2) << obj.distance_from_query << " | "
                  << obj.content << std::endl;
    }

    if (view.empty()) {
        std::cout << "  [Void] No influencers found in this sector." << std::endl;
    }

    return 0;
}
