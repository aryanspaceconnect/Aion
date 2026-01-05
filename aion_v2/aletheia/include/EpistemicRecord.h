#ifndef ALETHEIA_EPISTEMIC_RECORD_H
#define ALETHEIA_EPISTEMIC_RECORD_H

#include <cstdint>
#include <vector>
#include <cmath>
#include <algorithm>
#include <variant>
#include "Tuple.h"

namespace aion {
namespace aletheia {

    /**
     * @brief The Epistemic Record Engine.
     *
     * FIRST PRINCIPLES:
     * 1. Truth is not binary. It is a probability distribution.
     * 2. Contradiction is Information. Disagreement between sources is a signal.
     * 3. Decay is inevitable. Information value decreases with time unless reinforced.
     */

    using Confidence = float; // 0.0 to 1.0 (or Log-Odds)

    struct SourceCredibility {
        uint32_t source_id;
        float reliability; // Prior probability P(Source is Correct)
        uint64_t last_verified;
    };

    struct EpistemicMeta {
        Confidence confidence;
        uint32_t observation_count;
        uint64_t first_seen;
        uint64_t last_seen;
        float entropy; // Measure of internal conflict
    };

    /**
     * @brief A Value that can hold multiple conflicting truths.
     * "Superposition" of potential realities.
     */
    struct EpistemicValue {
        struct Candidate {
            storage::Value value;
            Confidence score;
            std::vector<uint32_t> supporting_sources;
        };

        std::vector<Candidate> candidates;

        // Collapse the superposition to the most likely value
        storage::Value collapse() const {
            if (candidates.empty()) return std::monostate{};

            const Candidate* best = &candidates[0];
            for (const auto& c : candidates) {
                if (c.score > best->score) best = &c;
            }
            return best->value;
        }

        void add_observation(const storage::Value& val, Confidence conf, uint32_t source) {
            for (auto& c : candidates) {
                if (values_equal(c.value, val)) {
                    // Bayes Update: P(H|E)
                    // Simplified: Additive log-odds or weighted average
                    c.score += conf; // Accumulate evidence
                    c.supporting_sources.push_back(source);
                    return;
                }
            }
            // New Candidate
            candidates.push_back({val, conf, {source}});
        }

    private:
        bool values_equal(const storage::Value& a, const storage::Value& b) {
            // Variant equality
            return a == b;
        }
    };

    /**
     * @brief Epistemic Record Wrapper.
     * Wraps a standard Tuple with Epistemic Metadata.
     */
    class EpistemicRecord {
    private:
        std::vector<EpistemicValue> fields_;
        EpistemicMeta meta_;

    public:
        EpistemicRecord(size_t field_count) {
            fields_.resize(field_count);
        }

        void observe(size_t col_idx, const storage::Value& val, Confidence conf, uint32_t source) {
            if (col_idx >= fields_.size()) return;
            fields_[col_idx].add_observation(val, conf, source);

            // Update Meta
            meta_.observation_count++;
            // Recompute Entropy
        }

        storage::Tuple materialize(const storage::Schema& schema) const {
            std::vector<storage::Value> collapsed_values;
            for (const auto& field : fields_) {
                collapsed_values.push_back(field.collapse());
            }
            return storage::Tuple::create(schema, collapsed_values);
        }

        // Serialization logic to persist this structure into SlottedPage
        // Format: [Meta][Count][Candidate1][Candidate2]...
        // Heavy format.
    };

} // namespace aletheia
} // namespace aion

#endif // ALETHEIA_EPISTEMIC_RECORD_H
