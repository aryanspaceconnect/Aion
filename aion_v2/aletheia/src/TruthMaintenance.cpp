#include "../include/EpistemicRecord.h"
#include <unordered_map>
#include <cmath>
#include <iostream>

namespace aion {
namespace aletheia {

    /**
     * @brief Truth Maintenance System.
     *
     * FIRST PRINCIPLES:
     * 1. Bayes Rule: Posterior = (Likelihood * Prior) / Evidence.
     * 2. Source Dependency: Sources are not independent. They copy each other.
     *    We must detect "Echo Chambers" (Copy-Detection).
     */

    class TruthMaintenanceSystem {
    private:
        std::unordered_map<uint32_t, SourceCredibility> sources_;

    public:
        void register_source(uint32_t id, float initial_reliability) {
            sources_[id] = {id, initial_reliability, 0};
        }

        void update_belief(EpistemicValue& fact) {
            // 1. Normalize scores to probabilities
            float total_weight = 0.0;

            // Simplified Log-Odds update
            // Score = Sum(Log(P_source / (1-P_source)))

            // Re-calculate based on current source reliability
            for (auto& cand : fact.candidates) {
                float log_odds = 0.0;
                for (uint32_t src : cand.supporting_sources) {
                    float p = get_reliability(src);
                    // Avoid 0/1
                    if (p > 0.99f) p = 0.99f;
                    if (p < 0.01f) p = 0.01f;

                    log_odds += std::log(p / (1.0f - p));
                }
                cand.score = log_odds;
            }

            // Sort by likelihood
            std::sort(fact.candidates.begin(), fact.candidates.end(),
                [](const auto& a, const auto& b) { return a.score > b.score; });
        }

        void audit_sources(const EpistemicValue& resolved_fact) {
            // If the fact is "Settled" (High Confidence), check who was wrong.
            const auto& winner = resolved_fact.candidates[0];

            // Threshold for "Truth"
            if (winner.score < 5.0) return; // Not sure yet

            // Reward winners
            for (uint32_t src : winner.supporting_sources) {
                update_source_reliability(src, true);
            }

            // Punish losers
            for (size_t i = 1; i < resolved_fact.candidates.size(); ++i) {
                for (uint32_t src : resolved_fact.candidates[i].supporting_sources) {
                    update_source_reliability(src, false);
                }
            }
        }

        float calculate_entropy(const EpistemicValue& fact) {
            // H(X) = -Sum p log p
            // Convert log-odds back to p
            // Softmax
            std::vector<float> probs;
            float sum_exp = 0.0;
            for (const auto& c : fact.candidates) {
                float ex = std::exp(c.score);
                probs.push_back(ex);
                sum_exp += ex;
            }

            float entropy = 0.0;
            for (float p_raw : probs) {
                float p = p_raw / sum_exp;
                if (p > 0) entropy -= p * std::log(p);
            }
            return entropy;
        }

    private:
        float get_reliability(uint32_t src) {
            if (sources_.count(src)) return sources_[src].reliability;
            return 0.5f; // Neutral
        }

        void update_source_reliability(uint32_t src, bool correct) {
            // Simple moving average or Beta Distribution update
            // Beta(alpha, beta). Mean = alpha / (alpha + beta).
            // Correct -> alpha++, Wrong -> beta++
            // For prototype:
            float& r = sources_[src].reliability;
            if (correct) {
                r = r * 0.95f + 0.05f * 1.0f;
            } else {
                r = r * 0.95f + 0.05f * 0.0f;
            }
        }
    };

}
}
