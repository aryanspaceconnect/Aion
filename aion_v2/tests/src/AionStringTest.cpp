#include "../../libaion/include/AionString.h"
#include <cassert>
#include <iostream>

using namespace aion;

void test_sso() {
    String s1("Short");
    assert(s1.length() == 5);
    assert(strcmp(s1.c_str(), "Short") == 0);

    // Boundary check (22 chars)
    String s2("1234567890123456789012");
    assert(s2.length() == 22);
    // Should be internal (check implementation details via friend or heuristic)
}

void test_heap() {
    String s1("This string is definitely longer than twenty-three characters.");
    assert(s1.length() > 23);
    assert(strcmp(s1.c_str(), "This string is definitely longer than twenty-three characters.") == 0);
}

void test_copy_move() {
    String s1("MoveMe");
    String s2 = std::move(s1);
    assert(s2.length() == 6);
    assert(s1.length() == 0); // Moved out

    String s3 = s2; // Copy
    assert(s3 == s2);
}

void test_kmp() {
    String text("ABABDABACDABABCABAB");
    String pat("ABABCABAB");
    size_t index = text.find(pat);
    assert(index == 10);

    size_t not_found = text.find(String("XYZ"));
    assert(not_found == (size_t)-1);
}

int main() {
    test_sso();
    test_heap();
    test_copy_move();
    test_kmp();
    std::cout << "AionString Tests Passed." << std::endl;
    return 0;
}
