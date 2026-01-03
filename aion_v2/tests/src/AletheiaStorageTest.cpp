#include "../../aletheia/include/SlottedPage.h"
#include <cassert>
#include <iostream>
#include <vector>
#include <random>
#include <memory>

using namespace aion::storage;

void test_slotted_page_basics() {
    std::cout << "[Test] Basics Start" << std::endl;
    auto buffer = std::make_unique<uint8_t[]>(PAGE_SIZE);
    SlottedPage::init(buffer.get(), 1);
    SlottedPage page(buffer.get());

    std::cout << "[Test] Insert 1" << std::endl;
    std::string data1 = "Hello Aion";
    SlotID id1 = page.insert_record((const uint8_t*)data1.data(), data1.length());
    assert(id1 != INVALID_SLOT_ID);

    std::cout << "[Test] Get 1" << std::endl;
    std::vector<uint8_t> out;
    page.get_record(id1, out);
    std::string res1(out.begin(), out.end());
    assert(res1 == data1);

    std::cout << "[Test] Fill" << std::endl;
    int count = 0;
    while (true) {
        SlotID id = page.insert_record((const uint8_t*)"A", 1);
        if (id == INVALID_SLOT_ID) break;
        count++;
    }
    std::cout << "Inserted " << count << " records before full." << std::endl;
    // Expected: Header (~32) + 1 Slot (4) + 1 Data (1) = 5 bytes overhead per record?
    // No. 1 Slot (4) + 1 Data (1) = 5.
    // 4096 / 5 ~= 800.
    assert(count > 500);
}

void test_fragmentation_and_compaction() {
    std::cout << "[Test] Frag Start" << std::endl;
    auto buffer = std::make_unique<uint8_t[]>(PAGE_SIZE);
    SlottedPage::init(buffer.get(), 2);
    SlottedPage page(buffer.get());

    std::vector<SlotID> ids;
    for(int i=0; i<10; ++i) {
        std::string s(100, 'A' + i);
        SlotID id = page.insert_record((const uint8_t*)s.data(), s.length());
        assert(id != INVALID_SLOT_ID);
        ids.push_back(id);
    }
    std::cout << "[Test] Frag Inserted" << std::endl;

    for(int i=1; i<10; i+=2) {
        page.delete_record(ids[i]);
    }
    std::cout << "[Test] Frag Deleted" << std::endl;

    page.compact();
    std::cout << "[Test] Frag Compacted" << std::endl;

    for(int i=0; i<10; i+=2) {
        std::vector<uint8_t> out;
        page.get_record(ids[i], out);
        assert(out.size() == 100);
        assert(out[0] == 'A' + i);
    }

    std::cout << "Compaction Test Passed." << std::endl;
}

int main() {
    test_slotted_page_basics();
    test_fragmentation_and_compaction();
    return 0;
}
