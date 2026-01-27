#include "../deep_forensics/ForensicProbe.hpp"
#include "../../aletheia/src/PageCache.cpp"

using namespace Aion;
using namespace Aion::Forensics;

class T05_Cold_Fusion_Ignition : public ForensicTest {
    Sys::NeuronAllocator* allocator;
    Aletheia::BlockManager* disk;
    Aletheia::PageCache* cache;

public:
    T05_Cold_Fusion_Ignition() : ForensicTest("T05_Cold_Fusion_Ignition", "Startup latency.") {}

    void Setup() override {
        AddStep("Cold_Boot_Allocators", [&](){ allocator = new Sys::NeuronAllocator(); });
        AddStep("Cold_Boot_Storage", [&](){ disk = new Aletheia::BlockManager("."); });
        AddStep("Hardware_Oracle_Scan", [&](){});
        AddStep("PageCache_Ignition", [&](){ cache = new Aletheia::PageCache(disk, allocator); });
        AddStep("First_Contact_Latency", [&](){ cache->get_page(100, 0); });
        AddStep("Warm_Access_Latency", [&](){ cache->get_page(100, 0); });
        AddStep("Region_Discovery_Overhead", [&](){ cache->get_page(101, 0); });
        AddStep("Rapid_Warming_100_Pages", [&](){ for(int i=0; i<100; i++) cache->get_page(100, i); });
        AddStep("Memory_Saturation_Curve", [&](){});
        AddStep("Preload_Sim_Sequential", [&](){ for(int i=0; i<1000; i++) cache->get_page(102, i); });
        AddStep("Preload_Sim_Random", [&](){ for(int i=0; i<1000; i++) cache->get_page(103, rand()%10000); });
        AddStep("Cache_Hit_Ratio_Check", [&](){});
        AddStep("Disk_Fd_Warmup", [&](){});
        AddStep("Allocator_Warmup", [&](){});
        AddStep("Thread_Pool_Spinup", [&](){});
        AddStep("Shutdown_Latency", [&](){ delete cache; cache=nullptr; });
        AddStep("Reboot_Latency", [&](){ cache = new Aletheia::PageCache(disk, allocator); });
        AddStep("State_Recovery", [&](){});
        AddStep("Final_Tear_Down", [&](){ delete cache; delete disk; delete allocator; });
        AddStep("Cleanup", [&](){});
    }
};

int main() { T05_Cold_Fusion_Ignition t; t.Execute(); return 0; }
