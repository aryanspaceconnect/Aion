#ifndef AION_VECTOR_H
#define AION_VECTOR_H

#include <cstddef>
#include <cstdlib>
#include <cstring>
#include <memory>
#include <stdexcept>

namespace aion {
    template <typename T>
    class Vector {
    private:
        T* data_;
        size_t size_;
        size_t capacity_;
    public:
        Vector() : data_(nullptr), size_(0), capacity_(0) {}
        ~Vector() { std::free(data_); }

        void push_back(const T& val) {
            if (size_ == capacity_) {
                capacity_ = (capacity_ == 0) ? 8 : capacity_ * 2;
                T* new_data = (T*)std::realloc(data_, capacity_ * sizeof(T));
                if (!new_data) throw std::runtime_error("OOM");
                data_ = new_data;
            }
            data_[size_++] = val;
        }

        T& operator[](size_t i) { return data_[i]; }
        const T& operator[](size_t i) const { return data_[i]; }
        size_t size() const { return size_; }
        T* data() { return data_; }
    };
}
#endif
