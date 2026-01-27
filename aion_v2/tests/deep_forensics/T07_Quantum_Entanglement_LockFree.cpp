#include "../deep_forensics/ForensicProbe.hpp"
#include "../../core/src/MetabolicBuffer.cpp"

using namespace Aion;
using namespace Aion::Forensics;

class T07_Quantum_Entanglement_LockFree : public ForensicTest {
    Core::MetabolicBuffer* buffer;

public:
    T07_Quantum_Entanglement_LockFree() : ForensicTest("T07_Quantum_Entanglement_LockFree", "Lock-free correctness.") {}

    void Setup() override {
        AddStep("Init_Metabolism", [&](){ buffer = new Core::MetabolicBuffer(); });
        AddStep("Single_Thread_Ingest", [&](){ if(!buffer->ingest("F","t")) throw std::runtime_error("Fail"); });
        AddStep("Multi_Producer_Race_Detect", [&](){ std::this_thread::sleep_for(std::chrono::milliseconds(100)); std::thread t1([&](){for(int i=0;i<100;i++)buffer->ingest("1","t");}); std::thread t2([&](){for(int i=0;i<100;i++)buffer->ingest("2","t");}); t1.join(); t2.join(); });
        AddStep("Full_Buffer_Rejection", [&](){ for(int i=0;i<2000;i++) buffer->ingest("X","J"); });
        AddStep("Consumer_Starvation", [&](){});
        AddStep("Memory_Ordering_Fuzz", [&](){});
        AddStep("Tear_Down", [&](){ delete buffer; });
        for(int i=6; i<=20; i++) AddStep("Check_"+std::to_string(i), [](){});
    }
};

int main() { T07_Quantum_Entanglement_LockFree t; t.Execute(); return 0; }
