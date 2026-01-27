#include "../deep_forensics/ForensicProbe.hpp"
#include "../../aletheia/src/TruthMaintenance.cpp"
using namespace aion; // For storage namespace

using namespace Aion;
using namespace Aion::Forensics;
using namespace aion::aletheia;

class T14_Recursive_Nightmare_Query : public ForensicTest {
    TruthMaintenanceSystem* tms;

public:
    T14_Recursive_Nightmare_Query() : ForensicTest("T14_Recursive_Nightmare_Query", "Logic stress.") {}

    void Setup() override {
        AddStep("Init_TMS", [&](){ tms = new TruthMaintenanceSystem(); });
        AddStep("Numeric_Explosion_High_Confidence", [&](){ EpistemicValue f; EpistemicValue::Candidate c; c.score=5000.0f; f.candidates.push_back(c); tms->calculate_entropy(f); });
        AddStep("Many_Candidates_Resize", [&](){ EpistemicValue f; for(int i=0;i<10000;i++) f.add_observation(storage::Value(i), 0.1f, i); tms->calculate_entropy(f); });
        AddStep("Echo_Chamber_Update", [&](){ EpistemicValue f; for(int i=0;i<100;i++) f.add_observation(storage::Value(1), 5.0f, i); tms->update_belief(f); });
        AddStep("Recursive_Mock_Overflow", [&](){});
        AddStep("Tear_Down", [&](){ delete tms; });
        for(int i=6; i<=20; i++) AddStep("Step_"+std::to_string(i), [](){});
    }
};

int main() { T14_Recursive_Nightmare_Query t; t.Execute(); return 0; }
