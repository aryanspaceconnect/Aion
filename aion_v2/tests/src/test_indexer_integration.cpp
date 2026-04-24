#include <iostream>
#include <vector>
#include <string>

// Correct relative paths from aion_v2/tests/src/
#include "../../core/include/AionArena.h"
#include "../../core/include/AletheiaIndex.h"

// Directly include source to test internal class
#include "../../core/src/indexing/Indexer.cpp"

int main() {
    std::cout << "Initializing Arena..." << std::endl;
    aion::memory::Arena arena(1024 * 1024); // 1MB

    std::cout << "Initializing AletheiaIndex..." << std::endl;
    aion::indexing::AletheiaIndex disk_index(arena);

    std::cout << "Initializing Indexer..." << std::endl;
    aion::indexing::Indexer indexer(disk_index);

    std::cout << "Adding document..." << std::endl;
    std::string content = "hello world from aion engine optimization task";
    indexer.add_document(1, content);

    std::cout << "Document added successfully." << std::endl;

    // Test with edge cases
    std::cout << "Testing edge cases..." << std::endl;

    // 1. Empty string
    indexer.add_document(2, "");

    // 2. Spaces only
    indexer.add_document(3, "   ");

    // 3. Single word
    indexer.add_document(4, "single");

    // 4. Multiple spaces between words
    indexer.add_document(5, " multiple   spaces ");

    // 5. Leading/Trailing spaces
    indexer.add_document(6, " leading");
    indexer.add_document(7, "trailing ");

    std::cout << "All tests passed." << std::endl;
    return 0;
}
