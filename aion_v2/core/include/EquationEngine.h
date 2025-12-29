#ifndef AION_EQUATION_ENGINE_H
#define AION_EQUATION_ENGINE_H

#include <cmath>
#include <vector>
#include <string>

namespace aion {
namespace scoring {

    struct RankingWeights {
        double k1 = 1.2;  // Term saturation
        double b = 0.75;  // Length normalization
        double w_semantic = 0.3; // Weight for vector similarity
        double w_trust = 0.4;    // Weight for PageRank/Trust
    };

    /**
     * @brief The Equation Engine
     * Implements the 10 Mathematical Theories defined in MATH.md
     */
    class EquationEngine {
    private:
        RankingWeights weights;

    public:
        EquationEngine() {}

        void updateWeights(const RankingWeights& new_weights) {
            weights = new_weights;
        }

        // Theory #9: Okapi BM25 Implementation
        double scoreBM25(double tf, double idf, double doc_len, double avg_len) {
            double num = tf * (weights.k1 + 1);
            double den = tf + weights.k1 * (1 - weights.b + weights.b * (doc_len / avg_len));
            return idf * (num / den);
        }

        // Theory #8: Logistic Regression (Sigmoid)
        double computeTrust(double page_rank, double spam_score) {
            double z = (page_rank * 2.0) - (spam_score * 5.0);
            return 1.0 / (1.0 + std::exp(-z));
        }

        // Theory #1: Vector Space (Cosine Similarity)
        double scoreVector(const std::vector<float>& doc_vec, const std::vector<float>& query_vec) {
            float dot = 0.0f;
            float norm_d = 0.0f;
            float norm_q = 0.0f;

            // SIMD candidates
            for (size_t i = 0; i < doc_vec.size(); ++i) {
                dot += doc_vec[i] * query_vec[i];
                norm_d += doc_vec[i] * doc_vec[i];
                norm_q += query_vec[i] * query_vec[i];
            }

            if (norm_d == 0 || norm_q == 0) return 0.0;
            return dot / (std::sqrt(norm_d) * std::sqrt(norm_q));
        }

        // Final Fusion Equation
        double fuse(double bm25_score, double vec_score, double trust_score) {
            return bm25_score
                 + (vec_score * weights.w_semantic)
                 + (trust_score * weights.w_trust);
        }
    };

}
}

#endif
