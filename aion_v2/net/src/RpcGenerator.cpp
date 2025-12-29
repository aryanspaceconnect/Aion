#include <vector>
#include <tuple>
#include <string>
#include <type_traits>

namespace aion {
namespace net {

    // Reflection-lite for serialization

    template <typename T>
    void serialize(const T& t, std::vector<uint8_t>& buf);

    template <typename T>
    void deserialize(const std::vector<uint8_t>& buf, size_t& offset, T& t);

    // Primitive specializations (int, float, string)
    // ...

    // Struct serialization via tuple binding (requires C++17 structured bindings magic or manual 'tie')
    // Simplified: Users must implement 'reflect' method?
    // Or use macros: AION_RPC_STRUCT(MyStruct, field1, field2)

} // namespace net
} // namespace aion
