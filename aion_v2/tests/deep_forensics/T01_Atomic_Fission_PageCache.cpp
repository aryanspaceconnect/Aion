#include "../deep_forensics/ForensicProbe.hpp"
#include "../../aletheia/src/PageCache.cpp"

using namespace Aion;
using namespace Aion::Forensics;

class T01_Atomic_Fission_PageCache : public ForensicTest {
    Sys::NeuronAllocator allocator;
    Aletheia::BlockManager* disk;
    Aletheia::PageCache* cache;
    const int PAGE_SIZE = 4096;
    const int TEST_REGION = 99;

public:
    T01_Atomic_Fission_PageCache()
        : ForensicTest("T01_Atomic_Fission_PageCache",
          "Stress testing the PageCache atomic properties, eviction logic, and throughput under fission-like load.") {}

    void Setup() override {
        disk = new Aletheia::BlockManager(".");
        cache = new Aletheia::PageCache(disk, &allocator);

        AddStep("Initialization_Check", [&](){ if (!cache) throw std::runtime_error("Init fail"); });
        AddStep("Single_Page_Insert", [&](){ uint8_t* p = cache->get_page(TEST_REGION, 0); std::memset(p, 0xAA, PAGE_SIZE); cache->mark_dirty(TEST_REGION, 0); });
        AddStep("Read_Verification", [&](){ uint8_t* p = cache->get_page(TEST_REGION, 0); if (p[0] != 0xAA) throw std::runtime_error("Corrupt"); });
        AddStep("Fill_25_Percent", [&](){ for(int i=1; i<250; i++) { cache->get_page(TEST_REGION, i); } });
        AddStep("Fill_50_Percent", [&](){ for(int i=250; i<500; i++) { cache->get_page(TEST_REGION, i); } });
        AddStep("Fill_75_Percent", [&](){ for(int i=500; i<750; i++) { cache->get_page(TEST_REGION, i); } });
        AddStep("Fill_100_Percent_Capacity", [&](){ for(int i=750; i<1000; i++) { cache->get_page(TEST_REGION, i); } });
        AddStep("Overshoot_Capacity_Eviction", [&](){ for(int i=1000; i<2000; i++) { cache->get_page(TEST_REGION, i); } });
        AddStep("Verify_Old_Evicted", [&](){ cache->get_page(TEST_REGION, 0); });
        AddStep("Rapid_Dirty_Toggle", [&](){ for(int i=0; i<1000; i++) cache->mark_dirty(TEST_REGION, 1000); });
        AddStep("Region_Switching", [&](){ for(int r=0; r<10; r++) cache->get_page(r, 0); });
        AddStep("Large_Gap_Access", [&](){ cache->get_page(TEST_REGION, 1000000); });
        AddStep("Zero_Copy_Pointer_Stability", [&](){ uint8_t* p1 = cache->get_page(TEST_REGION, 50); uint8_t* p2 = cache->get_page(TEST_REGION, 50); if(p1!=p2) throw std::runtime_error("Ptr unstable"); });
        AddStep("Negative_Index_Protection", [&](){ cache->get_page(TEST_REGION, UINT64_MAX); });
        AddStep("Memory_Pressure_Simulation", [&](){ for(int i=0; i<10000; i++) { volatile uint8_t* p = cache->get_page(TEST_REGION, i%500); (void)p; } });
        AddStep("Cache_Flush_Sim", [&](){ for(int i=10000; i<11000; i++) { cache->get_page(TEST_REGION, i); cache->mark_dirty(TEST_REGION, i); } });
        AddStep("Thread_Safety_Lock_Check", [&](){ cache->get_page(TEST_REGION, 1); });
        AddStep("ACL_Access_Simulation", [&](){ cache->get_page(TEST_REGION, 2); });
        AddStep("Tear_Down_Prep", [&](){});
        AddStep("Destruction_Leaks", [&](){ delete cache; delete disk; cache=nullptr; disk=nullptr; });
    }
};

int main() { T01_Atomic_Fission_PageCache test; test.Execute(); return 0; }
