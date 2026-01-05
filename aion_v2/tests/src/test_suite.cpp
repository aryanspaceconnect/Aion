#include "../include/AionTest.h"
#include "../../libaion/include/AionString.h"
#include "../../libaion/include/AionVector.h"
#include "../../libaion/include/AionMap.h"
#include "../../aletheia/include/PageManager.h"
#include "../../aletheia/include/BPlusTree.h"

using namespace aion;
using namespace aion::test;

int main() {
    TestSuite suite;

    // --- LibAion Vector Tests (Heavy) ---
    suite.add("Vector Push & Resize", []() {
        Vector<int> v;
        for(int i=0; i<1000; ++i) v.push_back(i);
        assert_eq(v.size(), (size_t)1000, "Size should be 1000");
        assert_eq(v[999], 999, "Last element mismatch");

        v.resize(500);
        assert_eq(v.size(), (size_t)500, "Resize failed");
        assert_eq(v[499], 499, "Resize data corruption");
    });

    suite.add("Vector Move Semantics", []() {
        Vector<int> v1;
        v1.push_back(42);

        Vector<int> v2 = std::move(v1);
        assert_eq(v2.size(), (size_t)1, "Moved vector size wrong");
        assert_eq(v2[0], 42, "Moved data wrong");
        assert_eq(v1.size(), (size_t)0, "Source vector not empty");
    });

    suite.add("Vector Iterators", []() {
        Vector<int> v;
        v.push_back(1); v.push_back(2); v.push_back(3);
        int sum = 0;
        for(auto x : v) sum += x;
        assert_eq(sum, 6, "Iterator Loop Failed");
    });

    // --- Aletheia B+ Tree Tests (Heavy) ---
    suite.add("BPlusTree Split Logic", []() {
        system("rm -f test_split.db");
        storage::PageManager pm("test_split.db");
        storage::BPlusTree<uint64_t, uint64_t> tree(pm, "test_tree");

        // Force a split by inserting many items
        // Leaf Max ~ 254 items
        for(uint64_t i=0; i<300; ++i) {
            tree.insert(i, i * 10);
        }

        // Verify retrieval after split
        assert_eq(tree.search(0), (uint64_t)0, "Search 0 failed");
        assert_eq(tree.search(299), (uint64_t)2990, "Search 299 failed");

        system("rm -f test_split.db");
    });

    suite.run();
    return 0;
}
