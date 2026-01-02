#ifndef HELIX_EPISTEMIC_RECORD_H
#define HELIX_EPISTEMIC_RECORD_H
#include <vector>
#include <variant>
#include <string>
namespace aion { namespace helixdb {
    using Value = std::variant<std::monostate, int, float, std::string>;
    struct EpistemicValue {
        struct Candidate { Value v; float score; uint32_t src; };
        std::vector<Candidate> candidates;
        void add_observation(std::string v, float s, uint32_t src) {
            candidates.push_back({v, s, src});
        }
        Value collapse() { return candidates.empty() ? Value{} : candidates[0].v; }
    };
}}
#endif
