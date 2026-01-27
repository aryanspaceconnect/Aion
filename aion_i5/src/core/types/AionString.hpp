#pragma once

#include <cstdint>
#include <cstring>
#include <cstdlib>
#include <stdexcept>
#include <iostream>
#include "../memory/QuantumAllocator.hpp"

namespace Aion {
namespace I5 {
namespace Types {

/**
 * @brief String_i5
 * Corruption-Proof SSO String.
 *
 * LAYOUT STRATEGY:
 * Capacity is used to store the Long/Short flag.
 * - Long strings always have even capacity (or aligned).
 * - Bit 0 of Capacity is the Flag.
 *   - 0: Long (Pointer valid)
 *   - 1: Short (Data inline)
 *
 * This avoids the layout collision where s.size overlaps l.capacity.
 */
class String {
private:
    static const size_t SSO_CAPACITY = 23;

    struct LongLayout {
        size_t capacity; // LSB is 0
        size_t size;
        char* ptr;
    };

    struct ShortLayout {
        uint8_t flag; // LSB is 1. Also stores (size << 1) | 1 ?
                      // Actually, if we overlap capacity (size_t) with flag (uint8_t),
                      // on Little Endian, flag maps to LSB of capacity.
        char data[SSO_CAPACITY];
    };

    union {
        LongLayout l;
        ShortLayout s;
    };

public:
    String() {
        s.flag = 0x01; // Size 0, Flag 1 (Short)
        s.data[0] = '\0';
    }

    String(const char* str) {
        size_t len = std::strlen(str);
        if (len < SSO_CAPACITY) {
            // Short
            // Flag byte = (len << 1) | 1
            s.flag = (static_cast<uint8_t>(len) << 1) | 1;
            std::memcpy(s.data, str, len);
            s.data[len] = '\0';
        } else {
            // Long
            l.size = len;
            l.capacity = (len + 1) << 1; // Store capacity shifted or just aligned?
            // Let's store actual capacity, but ensure even.
            // (len+1) might be odd.
            size_t real_cap = len + 1;
            if (real_cap % 2 != 0) real_cap++;

            l.capacity = real_cap; // LSB is 0

            l.ptr = (char*)std::malloc(real_cap);
            if (!l.ptr) throw std::runtime_error("String OOM");
            std::memcpy(l.ptr, str, len + 1);
        }
    }

    ~String() {
        if (is_long()) {
            std::free(l.ptr);
        }
    }

    // Copy Constructor
    String(const String& other) {
        if (other.is_long()) {
            l.size = other.l.size;
            l.capacity = other.l.capacity;
            l.ptr = (char*)std::malloc(l.capacity);
            std::memcpy(l.ptr, other.l.ptr, l.size + 1);
        } else {
            s = other.s;
        }
    }

    bool is_long() const {
        // Check LSB of the first byte (which is LSB of capacity on LE)
        return (s.flag & 1) == 0;
    }

    size_t length() const {
        if (is_long()) {
            return l.size;
        } else {
            return s.flag >> 1;
        }
    }

    const char* c_str() const {
        return is_long() ? l.ptr : s.data;
    }
};

} // namespace Types
} // namespace I5
} // namespace Aion
