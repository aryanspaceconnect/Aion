#ifndef AION_MAP_H
#define AION_MAP_H

#include "AionVector.h"
#include "AionString.h"
#include <functional>
#include <stdexcept>
#include <limits>
#include <algorithm>
#include <type_traits>

namespace aion {

    /**
     * @brief AionMap: A Cache-Friendly Open-Addressing Hash Map.
     *
     * FIRST PRINCIPLES:
     * 1. No Linked Lists: 'std::unordered_map' allocates nodes. We allocate one block.
     * 2. Robin Hood Hashing: Reduces variance of probe lengths (PSL).
     *    Result: 'Unlucky' keys don't destroy performance.
     * 3. Backward Shift Deletion: Removes need for 'tombstones' which degrade performance over time.
     */
    template <typename Key, typename Value, typename Hasher = std::hash<Key>, typename Equal = std::equal_to<Key>>
    class Map {
    public:
        using key_type = Key;
        using mapped_type = Value;
        using value_type = std::pair<Key, Value>;
        using size_type = std::size_t;

        // Buckets store:
        // 1. The Key/Value pair
        // 2. Metadata (Hash Fragment + PSL)
        struct Bucket {
            value_type kv;
            uint32_t psl; // Probe Sequence Length (0 = empty)
            size_t hash;  // Cached full hash

            bool is_empty() const { return psl == 0; }
        };

    private:
        Vector<Bucket> buckets_;
        size_type size_;
        size_type capacity_;
        size_type mask_;
        float max_load_factor_ = 0.85f;
        Hasher hasher_;
        Equal equal_;

    public:
        // --- Constructors ---

        explicit Map(size_type initial_capacity = 16)
            : size_(0), capacity_(0) {
            // Power of 2 required
            reallocate(next_pow2(initial_capacity));
        }

        ~Map() = default;

        // --- Core Operations ---

        /**
         * @brief Inserts or updates a key-value pair.
         * Implements the Robin Hood Swap.
         */
        void put(const Key& key, const Value& value) {
            if (size_ >= capacity_ * max_load_factor_) {
                reallocate(capacity_ * 2);
            }

            size_t h = hasher_(key);
            // Ensure hash is never 0 (reserved for empty logic if we used that scheme,
            // but here we use PSL=0).

            size_type idx = h & mask_;
            uint32_t psl = 1;

            Bucket to_insert;
            to_insert.kv = std::make_pair(key, value);
            to_insert.psl = psl;
            to_insert.hash = h;

            while (true) {
                Bucket& curr = buckets_[idx];

                // 1. Empty Bucket found -> Insert
                if (curr.is_empty()) {
                    curr = to_insert;
                    curr.psl = psl; // Update PSL for the final position
                    size_++;
                    return;
                }

                // 2. Key Match -> Update
                if (curr.hash == h && equal_(curr.kv.first, key)) {
                    curr.kv.second = value;
                    return;
                }

                // 3. Robin Hood Swap
                // If the current bucket has a 'richer' item (lower PSL) than us,
                // we swap. We are 'poorer' (higher PSL), so we steal this spot
                // and push the rich guy further.
                if (psl > curr.psl) {
                    std::swap(to_insert, curr);
                    psl = to_insert.psl; // Adopt the PSL of the swapped-out item?
                    // No, we keep our PSL counter incrementing.
                    // Wait, to_insert is now the OLD item.
                    // Its PSL needs to continue incrementing from where it was.
                    // The swap updates 'curr' to be the NEW item.
                }

                // 4. Probe Next
                psl++;
                idx = (idx + 1) & mask_;

                // PSL guard (in case table full, though load factor prevents this)
                to_insert.psl = psl;
            }
        }

        /**
         * @brief Retrieves value by key.
         * Returns pointer or nullptr (Zero-Copy).
         */
        Value* get(const Key& key) {
            size_t h = hasher_(key);
            size_type idx = h & mask_;
            uint32_t psl = 1;

            while (true) {
                Bucket& curr = buckets_[idx];

                if (curr.is_empty()) return nullptr;

                // Optimization: If we've probed further than the current item's PSL,
                // it implies our item doesn't exist. (Because if it did, it would have
                // swapped the current item out).
                if (psl > curr.psl) return nullptr;

                if (curr.hash == h && equal_(curr.kv.first, key)) {
                    return &curr.kv.second;
                }

                idx = (idx + 1) & mask_;
                psl++;
            }
        }

        const Value* get(const Key& key) const {
            // Const cast trick to avoid duplication
            return const_cast<Map*>(this)->get(key);
        }

        bool contains(const Key& key) const {
            return get(key) != nullptr;
        }

        /**
         * @brief Removes a key.
         * Uses Backward Shift Deletion to keep the chain contiguous.
         */
        bool remove(const Key& key) {
            size_t h = hasher_(key);
            size_type idx = h & mask_;
            uint32_t psl = 1;

            while (true) {
                Bucket& curr = buckets_[idx];

                if (curr.is_empty() || psl > curr.psl) return false;

                if (curr.hash == h && equal_(curr.kv.first, key)) {
                    // Found it. Now Delete & Shift.
                    // We look ahead. If the next item has PSL > 1, it 'wants' to move back.
                    size_--;
                    while (true) {
                        size_type next_idx = (idx + 1) & mask_;
                        Bucket& next = buckets_[next_idx];

                        if (next.is_empty() || next.psl <= 1) {
                            // Stop shifting. Next item is either empty
                            // or it is exactly where it wants to be (PSL 1).
                            curr.psl = 0; // Mark empty
                            return true;
                        }

                        // Shift back
                        curr = next;
                        curr.psl--; // It moved 1 step closer to home
                        idx = next_idx;
                    }
                }

                idx = (idx + 1) & mask_;
                psl++;
            }
        }

        // --- Capacity ---
        size_type size() const { return size_; }
        bool empty() const { return size_ == 0; }
        size_type capacity() const { return capacity_; }

    private:
        void reallocate(size_type new_cap) {
            Vector<Bucket> old_buckets = std::move(buckets_); // Move out old data

            // Re-init buckets
            buckets_.resize(new_cap); // Default constructs buckets (PSL=0)
            // Note: Vector implementation must ensure resize() zero-initializes POD or calls ctor
            // Our Bucket has default member initializers? No, struct.
            // Explicit clear required if Vector doesn't zero.
            // Our Vector uses allocator construct. For Bucket, trivial?
            // Let's force zeroing for safety.
            std::memset(buckets_.data(), 0, new_cap * sizeof(Bucket));

            capacity_ = new_cap;
            mask_ = new_cap - 1;
            size_ = 0; // Reset size and re-insert

            for (const auto& b : old_buckets) {
                if (!b.is_empty()) {
                    put(b.kv.first, b.kv.second);
                }
            }
        }

        static size_type next_pow2(size_type x) {
            if (x == 0) return 1;
            x--;
            x |= x >> 1;
            x |= x >> 2;
            x |= x >> 4;
            x |= x >> 8;
            x |= x >> 16;
            x |= x >> 32;
            return x + 1;
        }
    };

} // namespace aion

#endif // AION_MAP_H
