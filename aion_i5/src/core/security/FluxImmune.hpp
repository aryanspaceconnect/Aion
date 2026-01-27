#pragma once

#include <vector>
#include <string>
#include <unordered_map>
#include <unordered_set>
#include <stack>
#include <mutex>
#include <iostream>

namespace Aion {
namespace I5 {
namespace Security {

/**
 * @brief FluxImmuneSystem
 * Replaces LeukocyteGC.
 * Fixes: Recursive Stack Overflow (T15).
 * Approach: Iterative DFS for graph traversal/deletion.
 */
class FluxImmuneSystem {
    std::unordered_map<std::string, std::vector<std::string>> graph;
    std::mutex mutex;

public:
    void add_link(const std::string& parent, const std::string& child) {
        std::lock_guard<std::mutex> lock(mutex);
        graph[parent].push_back(child);
    }

    void devour(const std::string& target) {
        std::lock_guard<std::mutex> lock(mutex);

        std::stack<std::string> stack;
        stack.push(target);

        std::unordered_set<std::string> visited;

        while(!stack.empty()) {
            std::string curr = stack.top();
            stack.pop();

            if (visited.count(curr)) continue;
            visited.insert(curr);

            // "Eat" the node (erase from graph key)
            // But we need children first to continue traversal
            if (graph.count(curr)) {
                for (const auto& child : graph[curr]) {
                    if (!visited.count(child)) {
                        stack.push(child);
                    }
                }
                graph.erase(curr);
            }

            // Log deletion
            // std::cout << "[FluxImmune] Sanitized: " << curr << std::endl;
        }
    }

    bool exists(const std::string& node) {
        std::lock_guard<std::mutex> lock(mutex);
        return graph.count(node);
    }
};

}
}
}
