#include <string>
#include <vector>
#include <iostream>
#include <mutex>
#include <thread>
#include <random>
#include <map>

namespace Aion {
namespace Security {

class PolymorphicEncryption {
public:
    // Rotates the key based on the content hash (Content-Addressed Encryption)
    // This means every piece of data has a unique key.
    static std::string encrypt(const std::string& data) {
        // Simulation of a chaotic cipher
        std::string cipher = data;
        char key = 0;
        for (char c : data) key ^= c; // Simple check-sum as key seed

        for (char& c : cipher) {
            c ^= key;
            key = (key + 1) * 3; // Rolling mutation
        }
        return cipher;
    }
};

class LeukocyteGC {
private:
    std::vector<std::string> malicious_signatures;
    bool hunting = true;
    std::thread hunter_thread;
    std::mutex data_mutex;

    // Simulated Graph Connection
    // In real system, this talks to Aletheia::LineageManager
    std::map<std::string, std::vector<std::string>> lineage_graph;

public:
    LeukocyteGC() {
        malicious_signatures = {"virus", "trojan", "fake_news_bot_v1"};
        hunter_thread = std::thread(&LeukocyteGC::hunt_loop, this);
    }

    ~LeukocyteGC() {
        hunting = false;
        if (hunter_thread.joinable()) hunter_thread.join();
    }

    void add_lineage(const std::string& parent, const std::string& child) {
        std::lock_guard<std::mutex> lock(data_mutex);
        lineage_graph[parent].push_back(child);
    }

    void mark_malicious(const std::string& source) {
        std::lock_guard<std::mutex> lock(data_mutex);
        malicious_signatures.push_back(source);
        std::cout << "[ImmuneSystem] Antibody created for: " << source << std::endl;
    }

    // Manual cleanup trigger for benchmarks/testing
    void eradicate(const std::string& node) {
        std::lock_guard<std::mutex> lock(data_mutex);
        devour(node);
    }

private:
    void hunt_loop() {
        while (hunting) {
            std::this_thread::sleep_for(std::chrono::milliseconds(100));
            std::lock_guard<std::mutex> lock(data_mutex);

            for (const auto& pathogen : malicious_signatures) {
                // If we find a node in the graph that matches a pathogen
                auto it = lineage_graph.find(pathogen);
                if (it != lineage_graph.end()) {
                    // PHAGOCYTOSIS: Devour the children recursively
                    devour(pathogen);
                }
            }
        }
    }

    void devour(const std::string& node) {
        std::cout << "[Leukocyte] Devouring node: " << node << std::endl;

        // Recursive deletion logic with map lookup optimization
        auto it = lineage_graph.find(node);
        if (it != lineage_graph.end()) {
            for (const auto& child : it->second) {
                devour(child);
            }
            lineage_graph.erase(it);
        }
    }
};

} // namespace Security
} // namespace Aion
