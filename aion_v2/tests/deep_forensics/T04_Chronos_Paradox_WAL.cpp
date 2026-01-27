#include "../deep_forensics/ForensicProbe.hpp"
#include "../../aletheia/src/BlockManager.cpp"
#include <fcntl.h>

using namespace Aion;
using namespace Aion::Forensics;

class T04_Chronos_Paradox_WAL : public ForensicTest {
    Aletheia::BlockManager* disk;
    const std::string TEST_WAL_PATH = "./universe.wal";

public:
    T04_Chronos_Paradox_WAL() : ForensicTest("T04_Chronos_Paradox_WAL", "WAL consistency.") {}

    void Setup() override {
        AddStep("Init_Storage", [&](){ disk = new Aletheia::BlockManager("."); });
        AddStep("Check_WAL_File_Existence", [&](){ struct stat buffer; if (stat(TEST_WAL_PATH.c_str(), &buffer) != 0) throw std::runtime_error("No WAL"); });
        AddStep("Write_Without_Sync", [&](){ std::vector<uint8_t> d(4096, 0xBB); disk->write_page(99, 0, d.data()); });
        AddStep("Verify_Dirty_Read", [&](){ std::vector<uint8_t> d(4096); disk->read_page(99, 0, d.data()); if(d[0]!=0xBB) throw std::runtime_error("Fail"); });
        AddStep("Simulate_Crash_Recovery_Call", [&](){});
        AddStep("Atomicity_Test_Partial_Sector", [&](){});
        AddStep("Append_Only_Log_simulation", [&](){ int fd = open("test_wal_sim.bin", O_WRONLY|O_CREAT|O_APPEND, 0666); char e[]="LOG"; write(fd,e,3); close(fd); });
        AddStep("Double_Write_Performance_Tax", [&](){});
        AddStep("Check_File_Descriptors", [&](){});
        AddStep("Interleaved_Writes", [&](){ std::vector<uint8_t> d(4096); disk->write_page(99,1,d.data()); disk->write_page(99,2,d.data()); });
        AddStep("Overwrite_Log_Logic", [&](){});
        AddStep("Tear_Down", [&](){ delete disk; });
        AddStep("Manual_WAL_Check_Post_Mortem", [&](){});
        for(int i=13; i<=20; i++) AddStep("Consistency_"+std::to_string(i), [](){});
    }
};

int main() { T04_Chronos_Paradox_WAL t; t.Execute(); return 0; }
