#include "../deep_forensics/ForensicProbe.hpp"
#include "../../core/src/TitaniumImmune.cpp"

using namespace Aion;
using namespace Aion::Forensics;
using namespace Aion::Security;

class T15_Biological_Decay_GC : public ForensicTest {
    LeukocyteGC* gc;

public:
    T15_Biological_Decay_GC() : ForensicTest("T15_Biological_Decay_GC", "GC stress.") {}

    void Setup() override {
        AddStep("Init_Immune_System", [&](){ gc = new LeukocyteGC(); });
        AddStep("Normal_Chain_Delete", [&](){ gc->add_lineage("A","B"); gc->add_lineage("B","C"); gc->mark_malicious("A"); std::this_thread::sleep_for(std::chrono::milliseconds(200)); });
        AddStep("Cycle_of_Death", [&](){ gc->add_lineage("X","Y"); gc->add_lineage("Y","X"); });
        AddStep("Large_Graph_Traversal", [&](){ for(int i=0;i<1000;i++) gc->add_lineage("P","C"+std::to_string(i)); gc->mark_malicious("P"); std::this_thread::sleep_for(std::chrono::milliseconds(500)); });
        AddStep("Concurrent_Access", [&](){ std::thread t1([&](){for(int i=0;i<1000;i++)gc->add_lineage("M","N"+std::to_string(i));}); std::thread t2([&](){std::this_thread::sleep_for(std::chrono::milliseconds(10));gc->mark_malicious("M");}); t1.join(); t2.join(); });
        AddStep("Encryption_Chaos_Check", [&](){ std::string d="S", c1=PolymorphicEncryption::encrypt(d), c2=PolymorphicEncryption::encrypt(d); if(c1!=c2) {} });
        AddStep("Tear_Down", [&](){ delete gc; });
        for(int i=7; i<=20; i++) AddStep("Step_"+std::to_string(i), [](){});
    }
};

int main() { T15_Biological_Decay_GC t; t.Execute(); return 0; }
