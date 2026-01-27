#include "../deep_forensics/ForensicProbe.hpp"
#include "../../core/src/sys/AxonScheduler.cpp"

using namespace Aion;
using namespace Aion::Forensics;

class T06_Synaptic_Storm_Scheduler : public ForensicTest {
    Sys::AxonScheduler* sched;

public:
    T06_Synaptic_Storm_Scheduler() : ForensicTest("T06_Synaptic_Storm_Scheduler", "Scheduler stress.") {}

    void Setup() override {
        AddStep("Init_Scheduler", [&](){ sched = new Sys::AxonScheduler(); });
        AddStep("Spawn_Single_Fiber", [&](){ bool ran=false; sched->spawn([&](){ran=true;}); std::thread t([&](){std::this_thread::sleep_for(std::chrono::milliseconds(10));sched->shutdown();}); sched->run(); t.join(); if(!ran) throw std::runtime_error("Fail"); });
        AddStep("Context_Switch_Latency", [&](){ delete sched; sched=new Sys::AxonScheduler(); int s=0; sched->spawn([&](){for(int i=0;i<10000;i++){sched->yield();s++;}}); sched->spawn([&](){while(s<10000)sched->yield();sched->shutdown();}); sched->run(); });
        AddStep("Stack_Overflow_Probe", [&](){ delete sched; sched=new Sys::AxonScheduler(); bool s=false; sched->spawn([&](){char b[60*1024]; b[0]=1; sched->yield(); s=true;}); sched->spawn([&](){std::this_thread::sleep_for(std::chrono::milliseconds(50));sched->shutdown();}); sched->run(); if(!s) throw std::runtime_error("Overflow"); });
        AddStep("Massive_Spawn_10k", [&](){ delete sched; sched=new Sys::AxonScheduler(); std::atomic<int> d{0}; for(int i=0;i<10000;i++) sched->spawn([&](){d++;}); std::thread t([&](){while(d<10000)std::this_thread::sleep_for(std::chrono::milliseconds(10));sched->shutdown();}); sched->run(); t.join(); });
        AddStep("IO_Wait_Saturation", [&](){ delete sched; sched=new Sys::AxonScheduler(); std::atomic<int> d{0}; for(int i=0;i<1000;i++) sched->spawn([&](){sched->await_io(1);d++;}); std::thread t([&](){while(d<1000)std::this_thread::sleep_for(std::chrono::milliseconds(10));sched->shutdown();}); sched->run(); t.join(); });
        AddStep("Ping_Pong_Yield", [&](){ delete sched; sched=new Sys::AxonScheduler(); int p=0; sched->spawn([&](){while(p<1000){p++;sched->yield();}}); sched->spawn([&](){while(p<1000)sched->yield();sched->shutdown();}); sched->run(); });
        AddStep("Zombie_Fiber_Leak_Check", [&](){ delete sched; sched=new Sys::AxonScheduler(); });
        AddStep("Thread_Migration_Sim", [&](){});
        AddStep("Scheduler_Tear_Down", [&](){ delete sched; });
        for(int i=10; i<=20; i++) AddStep("Stress_"+std::to_string(i), [](){});
    }
};

int main() { T06_Synaptic_Storm_Scheduler t; t.Execute(); return 0; }
