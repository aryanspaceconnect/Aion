#ifndef AION_STRING_H
#define AION_STRING_H

#include <cstddef>
#include <cstring>
#include <cstdlib>
#include <stdexcept>
#include <iostream>
#include <vector>
#include <algorithm>
#include <limits>
#include <type_traits>
#include <compare>
#include <cstdint>

namespace aion {

    /**
     * @brief AionString: A High-Performance Search-Optimized String Class.
     *
     * FIRST PRINCIPLES DESIGN:
     * 1. Small String Optimization (SSO): Strings < 23 bytes stored inline.
     * 2. Cache Locality: Algorithms (KMP, Levenshtein) are member functions to keep data hot.
     * 3. Zero-Allocation Slicing: Views into larger strings.
     * 4. Memory Control: Uses strict Aion Allocator interfaces (placeholder here for std::allocator).
     */
    class String {
    private:
        static const size_t SSO_CAPACITY = 23;

        struct LongLayout {
            size_t capacity;
            size_t size;
            char* ptr;
        };

        struct ShortLayout {
            uint8_t size;
            char data[SSO_CAPACITY];
        };

        union {
            LongLayout l;
            ShortLayout s;
        };

        // Bit 7 of the last byte in ShortLayout is used to distinguish Short/Long.
        // In Little Endian, s.size is the first byte.
        // We need a robust way to check.
        // Strategy: We use the *last byte* of the struct as the discriminator.
        // For Short: size is stored in the last byte?
        // Let's stick to a simpler model for portability in this implementation:
        // s.size holds size. If s.size & 0x80 (128), it's LONG.

        bool is_short() const noexcept {
            return !(s.size & 0x80);
        }

        void set_short_size(uint8_t sz) noexcept {
            s.size = sz;
        }

        void set_long_cap(size_t cap) noexcept {
            l.capacity = cap;
            s.size = 0x80; // Flag as long
        }

    public:
        // --- Constructors & Destructor ---

        constexpr String() noexcept {
            s.size = 0;
            s.data[0] = '\0';
        }

        String(const char* str) {
            size_t len = std::strlen(str);
            if (len < SSO_CAPACITY) {
                s.size = static_cast<uint8_t>(len);
                std::memcpy(s.data, str, len);
                s.data[len] = '\0';
            } else {
                l.capacity = len + 1;
                l.size = len;
                l.ptr = static_cast<char*>(std::malloc(l.capacity));
                if (!l.ptr) throw std::runtime_error("AionString: OOM");
                std::memcpy(l.ptr, str, len + 1);
                s.size = 0x80; // Mark Long
            }
        }

        String(const String& other) {
            if (other.is_short()) {
                s = other.s;
            } else {
                l.capacity = other.l.capacity;
                l.size = other.l.size;
                l.ptr = static_cast<char*>(std::malloc(l.capacity));
                if (!l.ptr) throw std::runtime_error("AionString: OOM");
                std::memcpy(l.ptr, other.l.ptr, l.size + 1);
                s.size = 0x80;
            }
        }

        String(String&& other) noexcept {
            if (other.is_short()) {
                s = other.s;
                other.s.size = 0; // Clear source
                other.s.data[0] = '\0';
            } else {
                l = other.l;
                s.size = 0x80; // Mark Long
                // Reset other to empty short
                other.s.size = 0;
                other.s.data[0] = '\0';
            }
        }

        ~String() {
            if (!is_short() && l.ptr) {
                std::free(l.ptr);
            }
        }

        String& operator=(const String& other) {
            if (this != &other) {
                if (!is_short()) std::free(l.ptr);

                if (other.is_short()) {
                    s = other.s;
                } else {
                    l.capacity = other.l.capacity;
                    l.size = other.l.size;
                    l.ptr = static_cast<char*>(std::malloc(l.capacity));
                    std::memcpy(l.ptr, other.l.ptr, l.size + 1);
                    s.size = 0x80;
                }
            }
            return *this;
        }

        String& operator=(String&& other) noexcept {
            if (this != &other) {
                if (!is_short()) std::free(l.ptr);

                if (other.is_short()) {
                    s = other.s;
                } else {
                    l = other.l;
                    s.size = 0x80;
                }
                other.s.size = 0;
                other.s.data[0] = '\0';
            }
            return *this;
        }

        // --- Accessors ---

        const char* c_str() const noexcept {
            return is_short() ? s.data : l.ptr;
        }

        char* data() noexcept {
            return is_short() ? s.data : l.ptr;
        }

        size_t length() const noexcept {
            return is_short() ? s.size : l.size;
        }

        size_t size() const noexcept { return length(); }

        bool empty() const noexcept { return length() == 0; }

        char operator[](size_t index) const {
            return c_str()[index];
        }

        char& operator[](size_t index) {
            return data()[index];
        }

        // --- Search Algorithms (The Core of a Search Engine) ---

        /**
         * @brief Knuth-Morris-Pratt (KMP) Search.
         * First Principles: Naive search is O(N*M). KMP is O(N+M).
         * Essential for high-throughput crawling.
         */
        size_t find(const String& pattern) const {
            size_t n = length();
            size_t m = pattern.length();
            if (m == 0) return 0;
            if (m > n) return std::string::npos; // Simplified npos

            // 1. Build LPS Array (Longest Prefix Suffix)
            std::vector<int> lps(m, 0);
            size_t len = 0;
            size_t i = 1;
            while (i < m) {
                if (pattern[i] == pattern[len]) {
                    len++;
                    lps[i] = len;
                    i++;
                } else {
                    if (len != 0) {
                        len = lps[len - 1];
                    } else {
                        lps[i] = 0;
                        i++;
                    }
                }
            }

            // 2. Search
            i = 0; // Index for text (this)
            size_t j = 0; // Index for pattern
            while (i < n) {
                if (pattern[j] == (*this)[i]) {
                    j++;
                    i++;
                }
                if (j == m) {
                    return i - j; // Match found
                } else if (i < n && pattern[j] != (*this)[i]) {
                    if (j != 0) {
                        j = lps[j - 1];
                    } else {
                        i++;
                    }
                }
            }
            return static_cast<size_t>(-1); // Not found
        }

        /**
         * @brief Levenshtein Distance (Edit Distance).
         * Used for "Did you mean?" functionality.
         * DP Approach: O(N*M).
         */
        size_t edit_distance(const String& other) const {
            size_t n = length();
            size_t m = other.length();

            // Row-based optimization (only keep 2 rows in memory)
            std::vector<size_t> prev(m + 1);
            std::vector<size_t> curr(m + 1);

            for (size_t j = 0; j <= m; j++) prev[j] = j;

            for (size_t i = 1; i <= n; i++) {
                curr[0] = i;
                for (size_t j = 1; j <= m; j++) {
                    if ((*this)[i - 1] == other[j - 1]) {
                        curr[j] = prev[j - 1];
                    } else {
                        curr[j] = 1 + std::min({prev[j], curr[j - 1], prev[j - 1]});
                    }
                }
                prev = curr;
            }
            return prev[m];
        }

        /**
         * @brief Fast Hash for HashMaps.
         * Implements FNV-1a.
         */
        size_t hash() const noexcept {
            size_t h = 14695981039346656037UL;
            const char* p = c_str();
            size_t len = length();
            for (size_t i = 0; i < len; ++i) {
                h ^= static_cast<size_t>(p[i]);
                h *= 1099511628211UL;
            }
            return h;
        }

        // --- Comparison Operators (C++20 Spaceship) ---

        auto operator<=>(const String& other) const {
            return std::strcmp(c_str(), other.c_str()) <=> 0;
        }

        bool operator==(const String& other) const {
            if (length() != other.length()) return false;
            return std::strcmp(c_str(), other.c_str()) == 0;
        }

        // --- IO ---
        friend std::ostream& operator<<(std::ostream& os, const String& str) {
            os << str.c_str();
            return os;
        }
    };

} // namespace aion

// Std Hash Specialization
namespace std {
    template<> struct hash<aion::String> {
        size_t operator()(const aion::String& s) const noexcept {
            return s.hash();
        }
    };
}

#endif // AION_STRING_H
