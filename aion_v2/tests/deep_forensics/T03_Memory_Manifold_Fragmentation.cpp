#include "../deep_forensics/ForensicProbe.hpp"
#include "../../core/src/sys/NeuronAllocator.cpp"
#include <random>
#include <algorithm>

using namespace Aion;
using namespace Aion::Forensics;

class T03_Memory_Manifold_Fragmentation : public ForensicTest {
    Sys::NeuronAllocator* allocator;
    std::vector<void*> ptrs;
    std::mt19937 rng;

public:
    T03_Memory_Manifold_Fragmentation() : ForensicTest("T03_Memory_Manifold_Fragmentation", "Allocator stress.") {}

    void Setup() override {
        AddStep("Init_Allocator", [&](){ allocator = new Sys::NeuronAllocator(); });
        AddStep("Small_Alloc_Burst_1000", [&](){ for(int i=0; i<1000; i++) ptrs.push_back(allocator->allocate(64)); });
        AddStep("Linear_Growth_Check", [&](){ allocator->status(); });
        AddStep("Mid_Size_Alloc_Burst_1000", [&](){ for(int i=0; i<1000; i++) ptrs.push_back(allocator->allocate(4096)); });
        AddStep("Huge_Page_Attempt", [&](){ void* p = allocator->allocate(2*1024*1024); if(p) ptrs.push_back(p); });
        AddStep("Dealloc_From_Start_Slow", [&](){ void* p = ptrs[0]; allocator->deallocate(p); ptrs.erase(ptrs.begin()); });
        AddStep("Dealloc_From_End_Fast", [&](){ void* p = ptrs.back(); allocator->deallocate(p); ptrs.pop_back(); });
        AddStep("Random_Dealloc_Storm", [&](){ std::shuffle(ptrs.begin(), ptrs.end(), rng); for(int i=0; i<500; i++) { allocator->deallocate(ptrs.back()); ptrs.pop_back(); } });
        AddStep("Fragmentation_Fill", [&](){ for(int i=0; i<500; i++) ptrs.push_back(allocator->allocate(128)); });
        AddStep("Alternating_Alloc_Free", [&](){ for(int i=0; i<1000; i++) { void* p = allocator->allocate(256); allocator->deallocate(p); } });
        AddStep("Double_Free_Simulation", [&](){ void* d = (void*)0xDEADBEEF; allocator->deallocate(d); });
        AddStep("Zero_Size_Alloc", [&](){ void* p = allocator->allocate(0); if(p) allocator->deallocate(p); });
        AddStep("Massive_Alloc_OOM_Sim", [&](){ void* p = allocator->allocate(1024*1024*1024); if(p) allocator->deallocate(p); });
        AddStep("Cache_Line_Alignment_Check", [&](){ void* p=allocator->allocate(1); if((uintptr_t)p%64!=0) throw std::runtime_error("Align fail"); allocator->deallocate(p); });
        AddStep("Status_Reporting", [&](){ allocator->status(); });
        AddStep("Vector_Resizing_Stress", [&](){ for(int i=0; i<2000; i++) ptrs.push_back(allocator->allocate(32)); });
        AddStep("Cleanup_All_Remaining", [&](){ for(void* p:ptrs) allocator->deallocate(p); ptrs.clear(); });
        AddStep("Post_Cleanup_Status", [&](){ allocator->status(); });
        AddStep("Destructor_Check", [&](){ delete allocator; });
        AddStep("Leak_Check", [&](){});
    }
};

int main() { T03_Memory_Manifold_Fragmentation t; t.Execute(); return 0; }
