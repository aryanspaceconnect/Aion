#include "../../aletheia/src/TruthMaintenance.cpp"
// Including .cpp to access internals for white-box testing
// In prod, link against library.

#include <iostream>
#include <cassert>
#include <vector>
#include <string>

using namespace aion::aletheia;
using namespace aion::storage;

void test_conflict_resolution() {
    std::cout << "\n[TEST] Epistemic Conflict Resolution (The Truth War)..." << std::endl;

    TruthMaintenanceSystem tms;

    // 1. Setup Sources
    uint32_t SRC_WIKI = 1;
    uint32_t SRC_TROLL = 2;

    tms.register_source(SRC_WIKI, 0.9f);  // High trust
    tms.register_source(SRC_TROLL, 0.4f); // Low trust

    // 2. Create a Record ("Capital of France")
    EpistemicRecord record(1); // 1 Column

    // 3. Observations
    // Wiki says Paris
    record.observe(0, std::string("Paris"), 2.0f, SRC_WIKI); // 2.0 log-odds ~= 88%

    // Troll says London
    record.observe(0, std::string("London"), 1.0f, SRC_TROLL); // 1.0 log-odds ~= 73%

    // 4. Update Belief
    // We need to access the inner EpistemicValue.
    // Since EpistemicRecord encapsulates it private, we assume we can inspect via materialize
    // or we add a debug accessor. For this test, let's modify EpistemicRecord to allow friend access or public.
    // Or better, let's test the TMS logic directly on a Value.

    EpistemicValue val;
    val.add_observation(std::string("Paris"), 2.0f, SRC_WIKI);
    val.add_observation(std::string("London"), 1.0f, SRC_TROLL);

    tms.update_belief(val);

    // 5. Verify Winner
    Value winner = val.collapse();
    std::string winner_str = std::get<std::string>(winner);

    std::cout << "  -> Source Wiki (0.9) says Paris." << std::endl;
    std::cout << "  -> Source Troll (0.4) says London." << std::endl;
    std::cout << "  -> System Believes: " << winner_str << std::endl;

    assert(winner_str == "Paris");

    // 6. The Twist: Wiki Reliability Crash
    std::cout << "  -> [EVENT] Wikipedia reliability downgraded to 0.1 (Hacked)." << std::endl;
    tms.register_source(SRC_WIKI, 0.1f);

    // Re-run TMS
    tms.update_belief(val);

    Value new_winner = val.collapse();
    std::string new_winner_str = std::get<std::string>(new_winner);

    std::cout << "  -> System Now Believes: " << new_winner_str << std::endl;

    // With Wiki at 0.1 (very likely wrong), its claim "Paris" becomes negative evidence?
    // Log(0.1 / 0.9) = Log(0.11) = -2.19.
    // Troll is 0.4. Log(0.4/0.6) = Log(0.66) = -0.4.
    // Both are negative (unreliable sources).
    // However, -0.4 is > -2.19. So "London" is "Less Wrong".

    assert(new_winner_str == "London");
    std::cout << "  [PASS] System successfully flipped truth based on source reputation." << std::endl;
}

void test_entropy_measurement() {
    std::cout << "\n[TEST] Entropy Measurement (Confusion Detection)..." << std::endl;

    TruthMaintenanceSystem tms;
    uint32_t SRC_A = 1;
    uint32_t SRC_B = 2;
    tms.register_source(SRC_A, 0.6f);
    tms.register_source(SRC_B, 0.6f);

    EpistemicValue val;
    val.add_observation(std::string("Yes"), 1.0f, SRC_A);
    val.add_observation(std::string("No"), 1.0f, SRC_B);

    tms.update_belief(val);

    float H = tms.calculate_entropy(val);
    std::cout << "  -> Entropy: " << H << std::endl;

    // Max entropy for 2 equal choices is ln(2) ~= 0.693
    // Since sources are equal reliability and equal confidence, entropy should be high.
    assert(H > 0.6);
    std::cout << "  [PASS] High Entropy detected for conflicting sources." << std::endl;
}

int main() {
    try {
        test_conflict_resolution();
        test_entropy_measurement();
    } catch (const std::exception& e) {
        std::cerr << "Test Failed: " << e.what() << std::endl;
        return 1;
    }
    return 0;
}
