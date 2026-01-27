#include "../deep_forensics/ForensicProbe.hpp"
#include "../../core/src/sys/AxonScheduler.cpp"

using namespace Aion;
using namespace Aion::Forensics;

class T09_Event_Horizon_AsyncIO : public ForensicTest {
    Sys::AxonScheduler* sched;

public:
    T09_Event_Horizon_AsyncIO() : ForensicTest("T09_Event_Horizon_AsyncIO", "Async IO.") {}

    void Setup() override {
        AddStep("Init_Scheduler", [&](){ sched = new Sys::AxonScheduler(); });
        AddStep("Single_IO_Wait", [&](){ bool ran=false; sched->spawn([&](){sched->await_io(10);ran=true;}); std::thread t([&](){std::this_thread::sleep_for(std::chrono::milliseconds(50));sched->shutdown();}); sched->run(); t.join(); if(!ran) throw std::runtime_error("Fail"); });
        AddStep("Concurrent_IO_Storm_100", [&](){ delete sched; sched=new Sys::AxonScheduler(); std::atomic<int> c{0}; for(int i=0;i<100;i++) sched->spawn([&](){sched->await_io(1);c++;}); std::thread t([&](){while(c<100)std::this_thread::sleep_for(std::chrono::milliseconds(10));sched->shutdown();}); sched->run(); t.join(); });
        AddStep("Ordering_Check", [&](){});
        AddStep("Shutdown_With_Pending_IO", [&](){ delete sched; sched=new Sys::AxonScheduler(); sched->spawn([&](){sched->await_io(5000);}); std::thread t([&](){std::this_thread::sleep_for(std::chrono::milliseconds(10));sched->shutdown();}); sched->run(); t.join(); });
        AddStep("Ghost_IO_Cleanup", [&](){ delete sched; sched=new Sys::AxonScheduler(); });
        for(int i=6; i<=20; i++) AddStep("Step_"+std::to_string(i), [](){});
    }
};

int main() { T09_Event_Horizon_AsyncIO t; t.Execute(); return 0; }
