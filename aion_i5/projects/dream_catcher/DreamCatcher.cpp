#include <iostream>
#include <vector>
#include <string>
#include <sstream>
#include <random>
#include <thread>
#include <iomanip>
#include <unordered_map>

// Include Core Aion i5 Components
#include "../../src/core/search/HolographicMemory.hpp"
#include "../../src/core/scheduler/EntropicScheduler.hpp"
#include "../../src/core/memory/QuantumAllocator.hpp"

using namespace Aion::I5;

struct Dream {
    int id;
    std::string text;
    std::vector<double> embedding;
    double weirdness; // Entropy
};

/**
 * @brief DreamCatcher
 * An agent that prioritizes "weird" data.
 */
class DreamCatcher {
    Search::HolographicMemory memory;
    Scheduler::EntropicScheduler curiosity;
    Memory::QuantumAllocator allocator;
    int dream_counter = 0;
    std::unordered_map<int, Dream> dream_store;

public:
    DreamCatcher() : memory(10) {} // 10-dimensional space for demo

    void run() {
        std::cout << "=== DreamCatcher: The Curious Agent ===" << std::endl;
        std::cout << "Commands:" << std::endl;
        std::cout << "  dream <text> <weirdness_0_to_1> : Inject a thought" << std::endl;
        std::cout << "  process                         : Let the agent think (processes highest weirdness)" << std::endl;
        std::cout << "  recall <dream_id>               : Find similar dreams" << std::endl;
        std::cout << "  recall_vec <v1>.. <v10>         : Recall by raw vector" << std::endl;
        std::cout << "  exit                            : Quit" << std::endl;

        std::string line;
        while (true) {
            std::cout << "\n> ";
            std::getline(std::cin, line);
            if (line == "exit") break;

            process_command(line);
        }
    }

private:
    void process_command(const std::string& line) {
        std::stringstream ss(line);
        std::string cmd;
        ss >> cmd;

        if (cmd == "dream") {
            std::string text_part, full_text;
            double weirdness;

            // Read weirdness first? No, args are text then weirdness.
            // Complex parsing. Let's assume weirdness is LAST arg.
            // This is a hacky CLI parser.
            std::vector<std::string> parts;
            std::string temp;
            while(ss >> temp) parts.push_back(temp);

            if (parts.empty()) return;
            try {
                weirdness = std::stod(parts.back());
                parts.pop_back();
            } catch (...) {
                weirdness = 0.5; // Default
            }

            for(const auto& s : parts) full_text += s + " ";

            // Create Dream
            int id = ++dream_counter;
            std::vector<double> vec = generate_embedding(full_text); // Mock embedding

            // Store persistently for recall
            dream_store[id] = {id, full_text, vec, weirdness};

            std::cout << "Received Dream #" << id << " (Weirdness: " << weirdness << "). Queued." << std::endl;

            // Spawn task with Priority = Weirdness
            curiosity.spawn([this, id, full_text, vec](){
                std::cout << "[Agent] Pondering Dream #" << id << ": '" << full_text << "'" << std::endl;
                // Store in memory
                memory.store(id, vec);
                std::cout << "[Agent] Memorized." << std::endl;
            }, weirdness);

        } else if (cmd == "process") {
            if (curiosity.empty()) {
                std::cout << "Mind is empty." << std::endl;
            } else {
                curiosity.run_next();
            }

        } else if (cmd == "recall") {
            int id;
            if (!(ss >> id)) {
                std::cout << "Error: Expected integer ID." << std::endl;
                return;
            }

            if (dream_store.find(id) == dream_store.end()) {
                std::cout << "Error: Dream #" << id << " not found in memory." << std::endl;
                return;
            }

            const Dream& query = dream_store[id];
            std::cout << "Recalling Dream #" << id << ": '" << query.text << "'" << std::endl;

            std::vector<int> similar_ids = memory.recall(query.embedding);

            // Filter out self
            std::vector<int> others;
            for(int sim_id : similar_ids) {
                if(sim_id != id) others.push_back(sim_id);
            }

            if (others.empty()) {
                std::cout << "  No other similar dreams found." << std::endl;
            } else {
                std::cout << "  Found " << others.size() << " similar dreams:" << std::endl;
                for (int sim_id : others) {
                    if (dream_store.count(sim_id)) {
                        std::cout << "    - #" << sim_id << ": " << dream_store[sim_id].text << std::endl;
                    }
                }
            }

        } else if (cmd == "recall_vec") {
            std::vector<double> query_vec;
            double val;
            bool valid = true;
            for(int i=0; i<10; ++i) {
                if (ss >> val) {
                    query_vec.push_back(val);
                } else {
                    valid = false;
                    break;
                }
            }

            if (!valid) {
                std::cout << "Error: Expected 10 vector components." << std::endl;
            } else {
                std::cout << "Recalling by Raw Vector..." << std::endl;
                std::vector<int> similar_ids = memory.recall(query_vec);

                if (similar_ids.empty()) {
                    std::cout << "  No similar dreams found." << std::endl;
                } else {
                    std::cout << "  Found " << similar_ids.size() << " similar dreams:" << std::endl;
                    for (int sim_id : similar_ids) {
                        if (dream_store.count(sim_id)) {
                            std::cout << "    - #" << sim_id << ": " << dream_store[sim_id].text << std::endl;
                        }
                    }
                }
            }
        }
    }

    std::vector<double> generate_embedding(const std::string& text) {
        // Deterministic pseudo-random vector from string hash
        std::vector<double> vec(10);
        size_t h = std::hash<std::string>{}(text);
        std::mt19937 gen(h);
        std::uniform_real_distribution<double> d(-1.0, 1.0);
        for(int i=0; i<10; ++i) vec[i] = d(gen);
        return vec;
    }
};

int main() {
    DreamCatcher bot;
    bot.run();
    return 0;
}
