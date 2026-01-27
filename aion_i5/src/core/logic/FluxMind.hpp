#pragma once

#include <vector>
#include <unordered_map>
#include <cmath>
#include <algorithm>
#include <mutex>

namespace Aion {
namespace I5 {
namespace Logic {

/**
 * @brief FluxMind
 * Fixes: Inverted Pressure, Numeric Overflow.
 */
class FluxSalienceGraph {
    struct Node {
        double entropy;
        double pressure;
        std::vector<int> dependencies; // Nodes I depend on
        std::vector<int> dependents;   // Nodes that depend on me
    };
    std::unordered_map<int, Node> nodes;
    std::mutex mutex;

public:
    void add_node(int id, double entropy) {
        std::lock_guard<std::mutex> lock(mutex);
        nodes[id].entropy = entropy;
    }

    void link(int dependent, int dependency) {
        std::lock_guard<std::mutex> lock(mutex);
        nodes[dependent].dependencies.push_back(dependency);
        nodes[dependency].dependents.push_back(dependent);
    }

    void propagate() {
        std::lock_guard<std::mutex> lock(mutex);

        // 1. Reset Pressure
        for(auto& pair : nodes) pair.second.pressure = 0;

        // 2. Flow: Dependent (Confused) -> Dependency (Needs Clarity)
        // "I am confused, so YOU need to be clear."
        for(auto& pair : nodes) {
            int id = pair.first;
            Node& n = pair.second;

            // My contribution to pressure is my entropy
            if (n.entropy > 0.01) {
                double pressure_to_send = n.entropy;
                for (int dep_id : n.dependencies) {
                    nodes[dep_id].pressure += pressure_to_send;
                }
            }
        }
    }

    double get_pressure(int id) {
        return nodes[id].pressure;
    }
};

class FluxEpistemics {
public:
    // Log-Sum-Exp for safe entropy calculation in log-space
    // H(p) = - sum p * log(p)
    // If we have log_probs (scores), we can compute H without leaving log space fully?
    // Actually, entropy requires p.
    // But we can compute p from log_p safely.
    // If log_p is very small (e.g. -1000), p is 0.
    // If log_p is 0, p is 1.
    // The issue was exp(score) where score was > 700.

    static double safe_entropy(const std::vector<double>& scores) {
        // 1. Find max for LSE
        double max_score = -1e9;
        for(double s : scores) if(s > max_score) max_score = s;

        // 2. Compute Sum Exp (shifted)
        double sum_exp = 0;
        for(double s : scores) sum_exp += std::exp(s - max_score);

        double log_sum_exp = max_score + std::log(sum_exp);

        // 3. Compute Entropy
        double H = 0;
        for(double s : scores) {
            double log_p = s - log_sum_exp; // Normalized log probability
            // p * log_p
            // If log_p is very negative, p is 0.
            if (log_p > -50) { // Threshold for zero contribution
                H -= std::exp(log_p) * log_p;
            }
        }
        return H;
    }
};

}
}
}
