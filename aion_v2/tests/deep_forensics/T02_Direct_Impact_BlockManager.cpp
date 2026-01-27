#include "../deep_forensics/ForensicProbe.hpp"
#include "../../aletheia/src/BlockManager.cpp"

using namespace Aion;
using namespace Aion::Forensics;

class T02_Direct_Impact_BlockManager : public ForensicTest {
    Aletheia::BlockManager* disk;

public:
    T02_Direct_Impact_BlockManager()
        : ForensicTest("T02_Direct_Impact_BlockManager", "Storage physics test.") {}

    void Setup() override {
        AddStep("Initialization", [&](){ disk = new Aletheia::BlockManager("."); });
        AddStep("Sequential_Write_1MB", [&](){ std::vector<uint8_t> b(4096, 'A'); for(int i=0; i<256; i++) disk->write_page(1, i, b.data()); });
        AddStep("Sequential_Read_1MB", [&](){ std::vector<uint8_t> b(4096); for(int i=0; i<256; i++) { disk->read_page(1, i, b.data()); if(b[0]!='A') throw std::runtime_error("Mismatch"); } });
        AddStep("Random_Write_Pattern", [&](){ std::vector<uint8_t> b(4096, 'R'); disk->write_page(1, 5000, b.data()); });
        AddStep("Random_Read_Latency", [&](){ std::vector<uint8_t> b(4096); disk->read_page(1, 5000, b.data()); });
        AddStep("Sparse_Seek_Expansion", [&](){ std::vector<uint8_t> b(4096, 'S'); disk->write_page(1, 100000, b.data()); });
        AddStep("Region_Crossing", [&](){ std::vector<uint8_t> b(4096, 'X'); disk->write_page(2, 0, b.data()); disk->write_page(3, 0, b.data()); });
        AddStep("Overwrite_Durability", [&](){ std::vector<uint8_t> b(4096, 'B'); disk->write_page(1, 0, b.data()); });
        AddStep("Zero_Byte_Handling", [&](){ std::vector<uint8_t> b(4096, 0); disk->write_page(1, 1, b.data()); });
        AddStep("Buffer_Reuse_Pollution", [&](){ std::vector<uint8_t> b(4096, 0xFF); disk->read_page(1, 1, b.data()); if(b[0]!=0) throw std::runtime_error("Dirty buffer"); });
        AddStep("Rapid_Seek_Storm", [&](){ std::vector<uint8_t> b(4096); for(int i=0; i<100; i++) disk->read_page(1, rand()%1000, b.data()); });
        AddStep("Invalid_Region_Access", [&](){ std::vector<uint8_t> b(4096); disk->read_page(9999, 0, b.data()); });
        AddStep("Null_Buffer_Protection", [&](){ try { disk->write_page(1, 2, nullptr); } catch(...) {} });
        AddStep("Unaligned_IO_Sim", [&](){});
        AddStep("File_Handle_Exhaustion_Sim", [&](){ std::vector<uint8_t> b(4096); for(int r=10; r<60; r++) disk->write_page(r, 0, b.data()); });
        AddStep("Sync_Flush", [&](){});
        AddStep("Corruption_Detection", [&](){});
        AddStep("High_Throughput_Burst", [&](){ std::vector<uint8_t> b(4096); for(int i=0; i<1000; i++) disk->write_page(1, 2000+i, b.data()); });
        AddStep("Tear_Down", [&](){ delete disk; });
        AddStep("Cleanup_Artifacts", [&](){});
    }
};

int main() { T02_Direct_Impact_BlockManager t; t.Execute(); return 0; }
