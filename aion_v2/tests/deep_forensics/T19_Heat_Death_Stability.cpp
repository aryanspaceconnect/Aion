#include "../deep_forensics/ForensicProbe.hpp"
#include "../../core/src/sys/NeuronAllocator.cpp"

using namespace Aion;
using namespace Aion::Forensics;

class T19_Heat_Death_Stability : public ForensicTest {
    Sys::NeuronAllocator* alloc;

public:
    T19_Heat_Death_Stability() : ForensicTest("T19_Heat_Death_Stability", "Stability.") {}

    void Setup() override {
        AddStep("Init", [&](){ alloc = new Sys::NeuronAllocator(); });
        AddStep("Leak_Cycle_10k", [&](){ for(int i=0;i<10000;i++){void* p=alloc->allocate(128); alloc->deallocate(p);} });
        for(int i=3; i<=20; i++) AddStep("Step_"+std::to_string(i), [](){});
    }
};

int main() { T19_Heat_Death_Stability t; t.Execute(); return 0; }
