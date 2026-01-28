#pragma once

#include <vector>
#include <iostream>
#include <algorithm>
#include <cmath>
#include "../core/physics/SemanticSpace.hpp"

namespace SpaceConnect {
namespace Interface {

using namespace Physics;

struct CelestialObject {
    int id;
    std::string content;
    double mass;
    double distance_from_query;
};

class Telescope {
    SemanticSpace& universe;

public:
    Telescope(SemanticSpace& s) : universe(s) {}

    // "Search" is observing a region of space near the query coordinates
    std::vector<CelestialObject> observe(const std::vector<double>& query_coords, double radius) {
        std::vector<CelestialObject> view;
        Vector q(query_coords.size());
        q.coords = query_coords;

        const auto& particles = universe.get_universe();
        for (const auto& p : particles) {
            double dist_sq = q.distance_sq(p.position);
            if (dist_sq < radius * radius) {
                view.push_back({p.id, p.content, p.mass, std::sqrt(dist_sq)});
            }
        }

        // Sort by Mass (Importance) then Distance
        std::sort(view.begin(), view.end(), [](const CelestialObject& a, const CelestialObject& b) {
            // Formula: Gravity = Mass / Distance^2
            double g_a = a.mass / (a.distance_from_query * a.distance_from_query + 0.001);
            double g_b = b.mass / (b.distance_from_query * b.distance_from_query + 0.001);
            return g_a > g_b;
        });

        return view;
    }
};

}
}
