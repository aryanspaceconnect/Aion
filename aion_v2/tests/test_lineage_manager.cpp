#include <iostream>
#include <vector>
#include <cassert>
#include <filesystem>
#include "../aletheia/include/LineageManager.h"
#include "../aletheia/include/PageManager.h"

using namespace aion;
using namespace aion::aletheia;

void test_basic_insertion() {
    std::cout << "[Test] Basic Insertion..." << std::endl;
    std::string db_file = "test_lineage_basic.db";
    if (std::filesystem::exists(db_file)) std::filesystem::remove(db_file);

    {
        storage::PageManager pm(db_file, 1000);
        LineageManager lm(pm); // New Root

        CausalEdge edge1 = {1, 2, EdgeType::DERIVATION, 100, 123456789};
        lm.persist_edge(edge1);

        auto edges = lm.get_edges(1, true); // Forward
        assert(edges.size() == 1);
        assert(edges[0].dst == 2);

        auto back_edges = lm.get_edges(2, false); // Backward
        assert(back_edges.size() == 1);
        assert(back_edges[0].src == 1);

        std::cout << "  Root Page ID: " << lm.get_root_page_id() << std::endl;
    }
    std::filesystem::remove(db_file);
    std::cout << "[Pass] Basic Insertion" << std::endl;
}

void test_overflow() {
    std::cout << "[Test] Overflow Handling..." << std::endl;
    std::string db_file = "test_lineage_overflow.db";
    if (std::filesystem::exists(db_file)) std::filesystem::remove(db_file);

    {
        storage::PageManager pm(db_file, 2000);
        LineageManager lm(pm);

        // Fill a bucket.
        // SlottedPage size ~4096. Header ~32 bytes.
        // CausalEdge payload: NodeID(8) + Edge(Size)
        // Edge Size = 8*2 + 1 + 4 + 8 = 29 bytes.
        // Total per record = 8 + 29 = 37 bytes.
        // Slot overhead = 4 bytes.
        // Total per entry = 41 bytes.
        // 4000 / 41 ~= 97 entries per page.

        int count = 200; // Should trigger overflow (chaining)
        NodeID src = 10;

        for (int i = 0; i < count; ++i) {
            CausalEdge edge = {src, (NodeID)(100 + i), EdgeType::DERIVATION, 100, 0};
            lm.persist_edge(edge);
        }

        auto edges = lm.get_edges(src, true);
        std::cout << "  Inserted: " << count << ", Retrieved: " << edges.size() << std::endl;
        assert(edges.size() == count);

        // Verify backward edges for a few
        auto back = lm.get_edges(100 + 50, false);
        assert(back.size() == 1);
        assert(back[0].src == src);
    }
    std::filesystem::remove(db_file);
    std::cout << "[Pass] Overflow Handling" << std::endl;
}

void test_persistence() {
    std::cout << "[Test] Persistence..." << std::endl;
    std::string db_file = "test_lineage_persist.db";
    if (std::filesystem::exists(db_file)) std::filesystem::remove(db_file);

    storage::PageID root_id;

    // 1. Create and Insert
    {
        storage::PageManager pm(db_file, 1000);
        LineageManager lm(pm);
        root_id = lm.get_root_page_id();

        CausalEdge edge = {555, 666, EdgeType::COPY, 1, 999};
        lm.persist_edge(edge);
    }

    // 2. Re-open
    {
        storage::PageManager pm(db_file, 1000);
        LineageManager lm(pm, root_id); // Load existing root

        auto edges = lm.get_edges(555, true);
        assert(edges.size() == 1);
        assert(edges[0].dst == 666);
        assert(edges[0].type == EdgeType::COPY);

        // Check dynamic allocation state
        // Try inserting more to ensure state is valid
        CausalEdge edge2 = {555, 777, EdgeType::COPY, 1, 1000};
        lm.persist_edge(edge2);

        auto edges2 = lm.get_edges(555, true);
        assert(edges2.size() == 2);
    }

    std::filesystem::remove(db_file);
    std::cout << "[Pass] Persistence" << std::endl;
}

int main() {
    try {
        test_basic_insertion();
        test_overflow();
        test_persistence();
        std::cout << "All Tests Passed!" << std::endl;
    } catch (const std::exception& e) {
        std::cerr << "Test Failed: " << e.what() << std::endl;
        return 1;
    }
    return 0;
}
