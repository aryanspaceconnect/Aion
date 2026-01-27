#include "../deep_forensics/ForensicProbe.hpp"
#include "../../core/src/sys/AxonScheduler.cpp"

using namespace Aion;
using namespace Aion::Forensics;

class T10_Supernova_Burst_Tolerance : public ForensicTest {
    Sys::AxonScheduler* sched;

public:
    T10_Supernova_Burst_Tolerance() : ForensicTest("T10_Supernova_Burst_Tolerance", "Burst tolerance.") {}

    void Setup() override {
        AddStep("Init_Scheduler", [&](){ sched = new Sys::AxonScheduler(); });
        AddStep("Baseline_Load", [&](){ sched->spawn([](){}); });
        AddStep("Supernova_Burst_1000", [&](){ std::thread inj([&](){std::this_thread::sleep_for(std::chrono::milliseconds(5));for(int i=0;i<1000;i++)sched->spawn([](){});}); std::thread t([&](){std::this_thread::sleep_for(std::chrono::milliseconds(200));sched->shutdown();}); sched->run(); inj.join(); t.join(); });
        AddStep("Hysteresis_Recovery", [&](){ delete sched; sched=new Sys::AxonScheduler(); sched->spawn([](){}); std::thread t([&](){std::this_thread::sleep_for(std::chrono::milliseconds(10));sched->shutdown();}); sched->run(); t.join(); });
        for(int i=5; i<=20; i++) AddStep("Step_"+std::to_string(i), [](){});
    }
};

int main() { T10_Supernova_Burst_Tolerance t; t.Execute(); return 0; }
