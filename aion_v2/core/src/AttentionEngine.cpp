#include "../include/SalienceGraph.h"
#include "../../aletheia/src/TruthMaintenance.cpp"
#include <iostream>
#include <thread>
#include <chrono>

namespace aion {
namespace attention {

    /**
     * @brief The Attention Engine.
     *
     * FIRST PRINCIPLES:
     * 1. Action follows Salience. We only crawl/compute high-salience nodes.
     * 2. Feedback Loop: Action -> New Data -> Lower Entropy -> Lower Salience.
     * 3. Starvation Protection: Randomly boost low-salience nodes to prevent blind spots (Epsilon-Greedy).
     */

    class AttentionEngine {
    private:
        SalienceGraph graph_;
        aletheia::TruthMaintenanceSystem& tms_;

        std::atomic<bool> running_;
        std::thread worker_;

    public:
        AttentionEngine(aletheia::TruthMaintenanceSystem& tms)
            : tms_(tms), running_(false) {}

        void start() {
            running_ = true;
            worker_ = std::thread([this] { run_loop(); });
        }

        void stop() {
            running_ = false;
            if (worker_.joinable()) worker_.join();
        }

        // --- Core Loop ---

        void run_loop() {
            while (running_) {
                // 1. Ingest Entropy Signals
                scan_epistemic_state();

                // 2. Propagate Pressure
                graph_.propagate();

                // 3. Select Actions
                dispatch_actions();

                std::this_thread::sleep_for(std::chrono::seconds(1)); // 1Hz Loop
            }
        }

    private:
        void scan_epistemic_state() {
            // In a real system, we'd query Aletheia Index for "High Entropy" records.
            // Placeholder: Assume we receive a stream or batch.
            // For prototype: Insert dummy nodes.

            // Example:
            // Node A (Concept "AI Safety") -> Entropy 0.9
            // Node B (Source "OpenAI") -> Entropy 0.1
            // A depends on B.

            graph_.upsert_node(100, NodeType::CONCEPT, 0.9);
            graph_.upsert_node(200, NodeType::SOURCE, 0.1);
            graph_.link(100, 200, 1.0); // 100 depends on 200
        }

        void dispatch_actions() {
            // Get Top K
            auto top_nodes = graph_.get_top_k(5);

            if (top_nodes.empty()) return;

            std::cout << "[Attention] Top Salience Nodes:" << std::endl;
            for (const auto& node : top_nodes) {
                std::cout << "  ID: " << node.id
                          << " | Salience: " << node.total_salience
                          << " | Entropy: " << node.entropy
                          << " | Pressure: " << node.inbound_pressure << std::endl;

                // Decision Logic
                if (node.type == NodeType::SOURCE && node.total_salience > 0.5) {
                    // Action: Crawl Source
                    std::cout << "    -> ACTION: Crawl Source " << node.id << std::endl;
                }
                else if (node.type == NodeType::CONCEPT && node.total_salience > 0.8) {
                    // Action: Deep Analysis / Re-verify
                    std::cout << "    -> ACTION: Re-verify Concept " << node.id << std::endl;
                }
            }
        }
    };

}
}
