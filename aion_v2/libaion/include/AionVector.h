#ifndef AION_VECTOR_H
#define AION_VECTOR_H

#include <cstddef>
#include <cstdlib>
#include <cstring>
#include <memory>
#include <stdexcept>
#include <algorithm>
#include <type_traits>
#include <initializer_list>
#include <iterator>
#include <utility>
#include <limits>

namespace aion {

    /**
     * @brief AionVector: A High-Performance Dynamic Array.
     *
     * FIRST PRINCIPLES:
     * 1. Contiguous Memory: The only way to maximize CPU cache.
     * 2. Type Trait Optimization: If T is POD, use memcpy. If T is complex, use move constructors.
     * 3. Growth Factor: 1.5x (Golden Ratio approx) preferred over 2x to allow memory reuse in fragmented heaps.
     */
    template <typename T, typename Allocator = std::allocator<T>>
    class Vector {
    public:
        // --- Member Types ---
        using value_type = T;
        using allocator_type = Allocator;
        using size_type = std::size_t;
        using difference_type = std::ptrdiff_t;
        using reference = value_type&;
        using const_reference = const value_type&;
        using pointer = typename std::allocator_traits<Allocator>::pointer;
        using const_pointer = typename std::allocator_traits<Allocator>::const_pointer;
        using iterator = T*; // Simplified for raw speed (pointers are random access iterators)
        using const_iterator = const T*;
        using reverse_iterator = std::reverse_iterator<iterator>;
        using const_reverse_iterator = std::reverse_iterator<const_iterator>;

    private:
        pointer data_;
        size_type size_;
        size_type capacity_;
        [[no_unique_address]] Allocator alloc_; // C++20 optimization for empty allocators

        using AllocTraits = std::allocator_traits<Allocator>;

        // Helper: Check if we can use memcpy
        static constexpr bool is_trivial_copy = std::is_trivially_copyable_v<T>;
        static constexpr bool is_trivial_destruct = std::is_trivially_destructible_v<T>;

    public:
        // --- Constructors ---

        constexpr Vector() noexcept(noexcept(Allocator()))
            : data_(nullptr), size_(0), capacity_(0), alloc_(Allocator()) {}

        explicit Vector(const Allocator& alloc) noexcept
            : data_(nullptr), size_(0), capacity_(0), alloc_(alloc) {}

        explicit Vector(size_type count, const Allocator& alloc = Allocator())
            : data_(nullptr), size_(0), capacity_(0), alloc_(alloc) {
            resize(count);
        }

        Vector(size_type count, const T& value, const Allocator& alloc = Allocator())
            : data_(nullptr), size_(0), capacity_(0), alloc_(alloc) {
            resize(count, value);
        }

        // Copy Constructor
        Vector(const Vector& other)
            : data_(nullptr), size_(0), capacity_(0),
              alloc_(AllocTraits::select_on_container_copy_construction(other.alloc_)) {
            reserve(other.size_);
            if constexpr (is_trivial_copy) {
                std::memcpy(data_, other.data_, other.size_ * sizeof(T));
                size_ = other.size_;
            } else {
                for (const auto& elem : other) {
                    push_back(elem);
                }
            }
        }

        // Move Constructor
        Vector(Vector&& other) noexcept
            : data_(other.data_), size_(other.size_), capacity_(other.capacity_), alloc_(std::move(other.alloc_)) {
            other.data_ = nullptr;
            other.size_ = 0;
            other.capacity_ = 0;
        }

        // Initializer List
        Vector(std::initializer_list<T> init, const Allocator& alloc = Allocator())
            : data_(nullptr), size_(0), capacity_(0), alloc_(alloc) {
            reserve(init.size());
            if constexpr (is_trivial_copy) {
                std::memcpy(data_, init.begin(), init.size() * sizeof(T));
                size_ = init.size();
            } else {
                for (const auto& elem : init) {
                    push_back(elem);
                }
            }
        }

        ~Vector() {
            clear();
            if (data_) {
                AllocTraits::deallocate(alloc_, data_, capacity_);
            }
        }

        // --- Assignment ---

        Vector& operator=(const Vector& other) {
            if (this != &other) {
                // If allocator demands propagation
                if constexpr (AllocTraits::propagate_on_container_copy_assignment::value) {
                    if (alloc_ != other.alloc_) {
                        clear();
                        AllocTraits::deallocate(alloc_, data_, capacity_);
                        data_ = nullptr;
                        capacity_ = 0;
                        alloc_ = other.alloc_;
                    }
                }

                assign(other.begin(), other.end());
            }
            return *this;
        }

        Vector& operator=(Vector&& other) noexcept {
            if (this != &other) {
                clear();
                if (data_) AllocTraits::deallocate(alloc_, data_, capacity_);

                data_ = other.data_;
                size_ = other.size_;
                capacity_ = other.capacity_;
                alloc_ = std::move(other.alloc_);

                other.data_ = nullptr;
                other.size_ = 0;
                other.capacity_ = 0;
            }
            return *this;
        }

        // --- Iterators ---
        iterator begin() noexcept { return data_; }
        const_iterator begin() const noexcept { return data_; }
        iterator end() noexcept { return data_ + size_; }
        const_iterator end() const noexcept { return data_ + size_; }

        reverse_iterator rbegin() noexcept { return reverse_iterator(end()); }
        reverse_iterator rend() noexcept { return reverse_iterator(begin()); }

        // --- Access ---
        reference operator[](size_type pos) { return data_[pos]; }
        const_reference operator[](size_type pos) const { return data_[pos]; }

        reference at(size_type pos) {
            if (pos >= size_) throw std::out_of_range("Vector::at");
            return data_[pos];
        }

        T* data() noexcept { return data_; }
        const T* data() const noexcept { return data_; }

        reference front() { return data_[0]; }
        reference back() { return data_[size_ - 1]; }

        // --- Capacity ---
        bool empty() const noexcept { return size_ == 0; }
        size_type size() const noexcept { return size_; }
        size_type capacity() const noexcept { return capacity_; }

        void reserve(size_type new_cap) {
            if (new_cap <= capacity_) return;

            pointer new_data = AllocTraits::allocate(alloc_, new_cap);

            if (data_) {
                if constexpr (is_trivial_copy) {
                    std::memcpy(new_data, data_, size_ * sizeof(T));
                } else {
                    // Move elements
                    for (size_type i = 0; i < size_; ++i) {
                        AllocTraits::construct(alloc_, new_data + i, std::move_if_noexcept(data_[i]));
                        AllocTraits::destroy(alloc_, data_ + i);
                    }
                }
                AllocTraits::deallocate(alloc_, data_, capacity_);
            }

            data_ = new_data;
            capacity_ = new_cap;
        }

        void shrink_to_fit() {
            if (size_ == capacity_) return;
            if (size_ == 0) {
                if (data_) AllocTraits::deallocate(alloc_, data_, capacity_);
                data_ = nullptr;
                capacity_ = 0;
                return;
            }

            // Reallocate to exact size
            pointer new_data = AllocTraits::allocate(alloc_, size_);
            if constexpr (is_trivial_copy) {
                std::memcpy(new_data, data_, size_ * sizeof(T));
            } else {
                for (size_type i = 0; i < size_; ++i) {
                     AllocTraits::construct(alloc_, new_data + i, std::move_if_noexcept(data_[i]));
                     AllocTraits::destroy(alloc_, data_ + i);
                }
            }
            AllocTraits::deallocate(alloc_, data_, capacity_);
            data_ = new_data;
            capacity_ = size_;
        }

        // --- Modifiers ---

        void clear() noexcept {
            if constexpr (!is_trivial_destruct) {
                for (size_type i = 0; i < size_; ++i) {
                    AllocTraits::destroy(alloc_, data_ + i);
                }
            }
            size_ = 0;
        }

        void push_back(const T& value) {
            if (size_ == capacity_) grow();
            AllocTraits::construct(alloc_, data_ + size_, value);
            ++size_;
        }

        void push_back(T&& value) {
            if (size_ == capacity_) grow();
            AllocTraits::construct(alloc_, data_ + size_, std::move(value));
            ++size_;
        }

        template<typename... Args>
        reference emplace_back(Args&&... args) {
            if (size_ == capacity_) grow();
            AllocTraits::construct(alloc_, data_ + size_, std::forward<Args>(args)...);
            return data_[size_++];
        }

        void pop_back() {
            if (size_ > 0) {
                --size_;
                if constexpr (!is_trivial_destruct) {
                    AllocTraits::destroy(alloc_, data_ + size_);
                }
            }
        }

        void resize(size_type count) {
            if (count > size_) {
                reserve(count);
                for (size_type i = size_; i < count; ++i) {
                    AllocTraits::construct(alloc_, data_ + i);
                }
            } else {
                if constexpr (!is_trivial_destruct) {
                    for (size_type i = count; i < size_; ++i) {
                        AllocTraits::destroy(alloc_, data_ + i);
                    }
                }
            }
            size_ = count;
        }

        void resize(size_type count, const T& value) {
            if (count > size_) {
                reserve(count);
                for (size_type i = size_; i < count; ++i) {
                    AllocTraits::construct(alloc_, data_ + i, value);
                }
            } else {
                if constexpr (!is_trivial_destruct) {
                    for (size_type i = count; i < size_; ++i) {
                        AllocTraits::destroy(alloc_, data_ + i);
                    }
                }
            }
            size_ = count;
        }

        // Range Assign
        template<typename InputIt, typename = std::enable_if_t<!std::is_integral_v<InputIt>>>
        void assign(InputIt first, InputIt last) {
            clear();
            // Estimate size for reserve if random access
            if constexpr (std::is_same_v<typename std::iterator_traits<InputIt>::iterator_category, std::random_access_iterator_tag>) {
                reserve(std::distance(first, last));
            }
            for (; first != last; ++first) {
                push_back(*first);
            }
        }

    private:
        void grow() {
            // Golden Ratio Growth: 1.618 approx -> 1.5 for simplicity and reuse
            size_type new_cap = capacity_ + (capacity_ / 2);
            if (new_cap < size_ + 1) new_cap = size_ + 1;
            if (new_cap < 8) new_cap = 8; // Min size
            reserve(new_cap);
        }
    };

} // namespace aion

#endif // AION_VECTOR_H
