#ifndef AION_ALETHEIA_INDEX_H
#define AION_ALETHEIA_INDEX_H

#include <vector>
#include <string>
#include <unordered_map>
#include "AionArena.h"
#include <cstdint>

namespace aion {
namespace indexing {

    // First Principles:
    // A standard Inverted Index is Map<Term, List<DocID>>.
    // Pointers are 8 bytes. Integers are 4 bytes.
    // AletheiaIndex uses "VByte Compression" (Variable Byte) to store DocIDs in as few bytes as possible.
    // This allows the index to stay in CPU Cache (L3).

    struct PostingList {
        uint32_t count;
        uint8_t* compressed_data; // VByte encoded DocIDs and Frequencies
        size_t data_size;
    };

    class AletheiaIndex {
    private:
        memory::Arena& arena;
        // Using a custom "Open Addressing" map would be better, but for this step
        // we focus on the compressed posting lists.
        std::unordered_map<std::string, PostingList> index;

    public:
        AletheiaIndex(memory::Arena& mem_arena) : arena(mem_arena) {}

        // Encodes an integer using VByte (7 bits data, 1 bit continuation)
        void encodeVByte(uint32_t value, std::vector<uint8_t>& buffer) {
            while (value > 127) {
                buffer.push_back((value & 127) | 128);
                value >>= 7;
            }
            buffer.push_back(value & 127);
        }

        void addDocument(uint64_t doc_id, const std::string& content) {
            // In a real implementation, we would tokenize here using the Custom Lexer.
            // For now, we simulate tokenization.
            // This is just a placeholder for the logic.
        }

        // Low-level insertion
        void insertTerm(const std::string& term, uint64_t doc_id, uint32_t freq) {
            // 1. Calculate delta (DocID - LastDocID) for better compression
            // 2. Compress Delta and Freq
            // 3. Store in Arena

            // Simplified implementation for the prototype:
            std::vector<uint8_t> buffer;
            encodeVByte(doc_id, buffer);
            encodeVByte(freq, buffer);

            uint8_t* stored = arena.alloc<uint8_t>(buffer.size());
            std::memcpy(stored, buffer.data(), buffer.size());

            PostingList pl;
            pl.count = 1;
            pl.compressed_data = stored;
            pl.data_size = buffer.size();

            index[term] = pl; // Note: In reality, we'd merge with existing list
        }

        PostingList* getPostings(const std::string& term) {
            if (index.find(term) != index.end()) {
                return &index[term];
            }
            return nullptr;
        }
    };

}
}

#endif
