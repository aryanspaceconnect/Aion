#ifndef ALETHEIA_TUPLE_H
#define ALETHEIA_TUPLE_H

#include <vector>
#include <cstdint>
#include <cstring>
#include <string>
#include <variant>

namespace aion {
namespace storage {

    // FIRST PRINCIPLES:
    // 1. Columnar vs Row: Row store is better for OLTP (Point lookups).
    // 2. Alignment: Pad fields to machine words.
    // 3. Null Bitmap: 1 bit per column at start of tuple.

    enum class TypeID { INT32, INT64, FLOAT, DOUBLE, VARCHAR };

    using Value = std::variant<std::monostate, int32_t, int64_t, float, double, std::string>;

    struct Schema {
        std::vector<TypeID> types;

        size_t fixed_length() const {
            size_t len = 0;
            for (auto t : types) {
                switch(t) {
                    case TypeID::INT32: len += 4; break;
                    case TypeID::INT64: len += 8; break;
                    case TypeID::FLOAT: len += 4; break;
                    case TypeID::DOUBLE: len += 8; break;
                    case TypeID::VARCHAR: len += 4; break; // Offset + Len
                }
            }
            return len;
        }
    };

    class Tuple {
    private:
        std::vector<uint8_t> data_;

    public:
        static Tuple create(const Schema& schema, const std::vector<Value>& values) {
            Tuple t;
            // 1. Calculate Size
            // Header (Null Bitmap)
            size_t null_bytes = (values.size() + 7) / 8;
            size_t fixed_len = schema.fixed_length();
            size_t var_len = 0;

            for (const auto& v : values) {
                if (std::holds_alternative<std::string>(v)) {
                    var_len += std::get<std::string>(v).length();
                }
            }

            t.data_.resize(null_bytes + fixed_len + var_len);
            std::memset(t.data_.data(), 0, t.data_.size());

            // 2. Serialize
            uint8_t* ptr = t.data_.data();
            uint8_t* null_map = ptr;
            ptr += null_bytes;
            uint8_t* var_heap = ptr + fixed_len;

            for (size_t i = 0; i < values.size(); ++i) {
                const auto& v = values[i];
                // Assume not null for prototype

                std::visit([&](auto&& arg) {
                    using T = std::decay_t<decltype(arg)>;
                    if constexpr (std::is_same_v<T, std::string>) {
                        // Write Offset/Len to fixed area?
                        // Simplified: Write inline var len? No, standard is offset.
                        // We write offset relative to tuple start.
                        uint32_t offset = (uint32_t)(var_heap - t.data_.data());
                        std::memcpy(ptr, &offset, sizeof(uint32_t));
                        ptr += 4;

                        std::memcpy(var_heap, arg.data(), arg.length());
                        var_heap += arg.length();
                    } else {
                        std::memcpy(ptr, &arg, sizeof(T));
                        ptr += sizeof(T);
                    }
                }, v);
            }
            return t;
        }

        const uint8_t* data() const { return data_.data(); }
        size_t size() const { return data_.size(); }
    };

}
}

#endif // ALETHEIA_TUPLE_H
