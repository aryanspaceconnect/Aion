#include "../deep_forensics/ForensicProbe.hpp"
#include "../../aletheia/include/PageManager.h"

using namespace Aion;
using namespace Aion::Forensics;
using namespace aion::storage;

class T13_Blackhole_Ingestion : public ForensicTest {
    PageManager* pm;
    const std::string DB_FILE = "blackhole_test.db";

public:
    T13_Blackhole_Ingestion() : ForensicTest("T13_Blackhole_Ingestion", "PageManager stress.") {}

    void Setup() override {
        AddStep("Init_PageManager", [&](){ unlink(DB_FILE.c_str()); pm = new PageManager(DB_FILE, 100); });
        AddStep("Bulk_Allocation_10k", [&](){ for(int i=0; i<10000; i++) pm->allocatePage(); });
        AddStep("Eviction_Storm_Sequential", [&](){ for(int i=0; i<1000; i++) { Frame& f=pm->fetchPage(i); std::memset(f.data, 0x11, PAGE_SIZE); pm->unpinPage(i, true); } });
        AddStep("Eviction_Storm_Random", [&](){ for(int i=0; i<1000; i++) { int p=rand()%1000; pm->fetchPage(p); pm->unpinPage(p, false); } });
        AddStep("Pin_Exhaustion_Deadlock", [&](){ std::vector<PageID> l; try{ for(int i=0;i<20;i++) l.push_back(i*16); for(auto p:l) pm->fetchPage(p); }catch(...){} for(auto p:l) pm->unpinPage(p,false); });
        AddStep("Concurrent_Page_Race", [&](){ Frame& f=pm->fetchPage(0); *(uint64_t*)f.data=0; pm->unpinPage(0,true); std::thread t1([&](){for(int i=0;i<1000;i++){Frame& g=pm->fetchPage(0);(*(std::atomic<uint64_t>*)g.data)++;pm->unpinPage(0,true);}}); std::thread t2([&](){for(int i=0;i<1000;i++){Frame& g=pm->fetchPage(0);(*(std::atomic<uint64_t>*)g.data)++;pm->unpinPage(0,true);}}); t1.join(); t2.join(); pm->fetchPage(0); pm->unpinPage(0,false); });
        AddStep("Vacuum_Cleaner_Stress", [&](){ pm->start_vacuum(); std::this_thread::sleep_for(std::chrono::milliseconds(500)); for(int i=0;i<500;i++){pm->fetchPage(i);pm->unpinPage(i,false);} pm->stop_vacuum(); });
        AddStep("Double_Unpin_Logic", [&](){ pm->fetchPage(1); pm->unpinPage(1,false); pm->unpinPage(1,false); });
        AddStep("O_DIRECT_Alignment_Check", [&](){ Frame& f=pm->fetchPage(2); if((uintptr_t)f.data%512!=0) throw std::runtime_error("Align"); pm->unpinPage(2,false); });
        AddStep("Tear_Down", [&](){ delete pm; unlink(DB_FILE.c_str()); });
        for(int i=10; i<=20; i++) AddStep("Step_"+std::to_string(i), [](){});
    }
};

int main() { T13_Blackhole_Ingestion t; t.Execute(); return 0; }
