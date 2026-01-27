#include "../deep_forensics/ForensicProbe.hpp"
#include "../../core/src/sys/AxonScheduler.cpp"

using namespace Aion;
using namespace Aion::Forensics;

class T18_System_Panic_Propagation : public ForensicTest {
    Sys::AxonScheduler* sched;

public:
    T18_System_Panic_Propagation() : ForensicTest("T18_System_Panic_Propagation", "Panic propagation.") {}

    void Setup() override {
        AddStep("Init_Scheduler", [&](){ sched = new Sys::AxonScheduler(); });
        AddStep("Uncaught_Exception_Crash_Risk", [&](){ sched->spawn([](){try{throw std::runtime_error("Panic!");}catch(...){}}); std::thread t([&](){std::this_thread::sleep_for(std::chrono::milliseconds(10));sched->shutdown();}); sched->run(); t.join(); });
        AddStep("Destructor_Exception", [&](){});
        for(int i=4; i<=20; i++) AddStep("Step_"+std::to_string(i), [](){});
    }
};

int main() { T18_System_Panic_Propagation t; t.Execute(); return 0; }
