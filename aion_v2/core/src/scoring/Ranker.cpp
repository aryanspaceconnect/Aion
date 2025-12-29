#include <vector>
#include <algorithm>
#include <cmath>
#include <iostream>
#include "../../include/EquationEngine.h"
#include "../../../libaion/include/AionMath.h" // Assuming math definitions

namespace aion {
namespace scoring {

    struct ScoredDocument {
        uint64_t doc_id;
        double bm25_score;
        double vector_score;
        double pagerank_score;
        double final_score;
    };

    class Ranker {
    private:
        RankingWeights weights_;

    public:
        Ranker() {
            // Defaults
            weights_.k1 = 1.2;
            weights_.b = 0.75;
            weights_.w_semantic = 0.3;
            weights_.w_trust = 0.4;
        }

        void update_weights(const RankingWeights& w) {
            weights_ = w;
        }

        /**
         * @brief Fuses scores and sorts top-K.
         *
         * FIRST PRINCIPLES:
         * 1. Normalization: BM25 is unbounded. Cosine is [-1, 1]. PR is probability.
         *    We must map them to common scale.
         *    BM25 -> Sigmoid(BM25) or log(BM25).
         */
        std::vector<ScoredDocument> rank(
            const std::vector<ScoredDocument>& candidates,
            size_t k
        ) {
            if (candidates.empty()) return {};

            // 1. Compute Stats for Normalization
            double max_bm25 = 0.1;
            double max_pr = 0.1;

            for (const auto& doc : candidates) {
                if (doc.bm25_score > max_bm25) max_bm25 = doc.bm25_score;
                if (doc.pagerank_score > max_pr) max_pr = doc.pagerank_score;
            }

            // 2. Compute Final Score
            std::vector<ScoredDocument> ranked = candidates;

            for (auto& doc : ranked) {
                double norm_bm25 = doc.bm25_score / max_bm25;
                double norm_pr = std::log(1.0 + doc.pagerank_score) / std::log(1.0 + max_pr); // Log scale for PR
                double norm_vec = (doc.vector_score + 1.0) / 2.0; // [-1,1] -> [0,1]

                doc.final_score =
                    (norm_bm25 * 1.0) +
                    (norm_vec * weights_.w_semantic) +
                    (norm_pr * weights_.w_trust);
            }

            // 3. Top-K Sort
            // Partial sort is O(N log K), better than full sort O(N log N)
            size_t n = std::min(k, ranked.size());
            std::partial_sort(
                ranked.begin(),
                ranked.begin() + n,
                ranked.end(),
                [](const ScoredDocument& a, const ScoredDocument& b) {
                    return a.final_score > b.final_score; // Descending
                }
            );

            ranked.resize(n);
            return ranked;
        }
    };

} // namespace scoring
} // namespace aion
