#ifndef AION_SALIENCE_SIGNALS_H
#define AION_SALIENCE_SIGNALS_H

#include <cmath>
#include <vector>
#include <algorithm>
#include "../../aletheia/include/EpistemicRecord.h"
#include "../../aletheia/include/LineageGraph.h"

namespace aion {
namespace attention {

    /**
     * @brief Salience Signal Taxonomy.
     *
     * FIRST PRINCIPLES:
     * 1. Signals are Scalar: We must reduce complex state to a single 'Urgency' float.
     * 2. Signals are Composable: Total Salience = Weighted Sum of Signals.
     * 3. Signals are Contextual: A high entropy signal is good if we are exploring, bad if we are exploiting.
     */

    struct SignalContext {
        double current_time;
        double global_stress; // System load factor
    };

    class SignalComputer {
    public:
        // --- Signal 1: Epistemic Entropy ---
        // Measures how "confused" the system is about a fact.
        // Range: [0.0, 1.0] (Normalized)
        static double compute_entropy(const aletheia::EpistemicValue& val) {
            if (val.candidates.empty()) return 1.0; // Total ignorance = Max Entropy? Or 0?
            // Ignorance is distinct from Conflict.
            // Let's say Ignorance = High Salience (Need to learn).

            // Softmax Normalization
            std::vector<double> probs;
            double sum_exp = 0.0;
            for (const auto& c : val.candidates) {
                double ex = std::exp(c.score);
                probs.push_back(ex);
                sum_exp += ex;
            }

            double entropy = 0.0;
            for (double p_raw : probs) {
                double p = p_raw / sum_exp;
                if (p > 0) entropy -= p * std::log(p);
            }

            // Normalize: Max entropy for N candidates is log(N).
            // But N varies. We want a fixed range.
            // Let's use a sigmoid of raw entropy.
            return 1.0 - (1.0 / (1.0 + entropy));
        }

        // --- Signal 2: Causal Fan-Out (Dependency Mass) ---
        // Measures how many downstream nodes depend on this one.
        // "If I change, how much of the world breaks?"
        // Range: [0.0, 1.0] (Logarithmic)
        static double compute_fan_out(const std::vector<aletheia::NodeID>& dependents) {
            double count = (double)dependents.size();
            // Log scale: log10(1) = 0, log10(10) = 1, log10(100) = 2...
            // Map to [0,1] for range 0..1000?
            // Use: 1 - exp(-k * count)
            return 1.0 - std::exp(-0.01 * count);
        }

        // --- Signal 3: Temporal Instability (Volatility) ---
        // Measures rate of belief change.
        // High volatility -> Needs frequent re-check (High Salience).
        // Range: [0.0, 1.0]
        static double compute_volatility(const std::vector<double>& history) {
            if (history.size() < 2) return 0.0;

            double sum_delta = 0.0;
            for (size_t i = 1; i < history.size(); ++i) {
                sum_delta += std::abs(history[i] - history[i-1]);
            }
            double avg_delta = sum_delta / (history.size() - 1);

            // Sigmoid
            return 1.0 / (1.0 + std::exp(-avg_delta));
        }

        // --- Signal 4: Recomputation Cost (Negative Signal) ---
        // If something is expensive to compute, we should be hesitant to attend to it unless urgent.
        // "Laziness Pressure".
        static double compute_cost_penalty(double execution_time_ms) {
            // High cost -> Low score (Penalty)
            // But Salience is usually positive.
            // We return a Factor [0.0, 1.0] to multiply Salience by.
            // If cost is high, factor is low.
            return std::exp(-0.001 * execution_time_ms);
        }
    };

} // namespace attention
} // namespace aion

#endif // AION_SALIENCE_SIGNALS_H
