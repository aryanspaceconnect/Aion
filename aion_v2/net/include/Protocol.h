#ifndef AION_NET_PROTOCOL_H
#define AION_NET_PROTOCOL_H

#include <cstdint>
#include <vector>
#include <string>
#include <cstring>
#include <stdexcept>
#include "../../libaion/include/AionVector.h"

namespace aion {
namespace net {

    // FIRST PRINCIPLES:
    // 1. Fixed Header: Allows reading the length first, then the body.
    // 2. Little Endian: Standard for x86_64/ARM64. No conversion needed usually.
    // 3. Zero-Copy Serialization: Write directly to the output buffer.

    const uint32_t MAGIC = 0x41494F4E; // "AION"

    enum class MsgType : uint8_t {
        PING = 0x01,
        PONG = 0x02,
        SEARCH_QUERY = 0x10,
        SEARCH_RESULT = 0x11,
        INDEX_DOC = 0x20,
        INDEX_ACK = 0x21,
        ERROR = 0xFF
    };

    #pragma pack(push, 1)
    struct PacketHeader {
        uint32_t magic;
        uint32_t length; // Body Length
        uint8_t type;
        uint64_t request_id;
    };
    #pragma pack(pop)

    class Protocol {
    public:
        // --- Serialization ---

        static void serialize(MsgType type, uint64_t req_id, const std::vector<uint8_t>& body, std::vector<uint8_t>& out) {
            size_t total_size = sizeof(PacketHeader) + body.size();
            size_t old_size = out.size();
            out.resize(old_size + total_size);

            PacketHeader* h = reinterpret_cast<PacketHeader*>(out.data() + old_size);
            h->magic = MAGIC;
            h->length = static_cast<uint32_t>(body.size());
            h->type = static_cast<uint8_t>(type);
            h->request_id = req_id;

            if (!body.empty()) {
                std::memcpy(out.data() + old_size + sizeof(PacketHeader), body.data(), body.size());
            }
        }

        static void serialize_string(const std::string& str, std::vector<uint8_t>& out) {
            uint32_t len = static_cast<uint32_t>(str.length());
            size_t old_size = out.size();
            out.resize(old_size + sizeof(uint32_t) + len);

            std::memcpy(out.data() + old_size, &len, sizeof(uint32_t));
            std::memcpy(out.data() + old_size + sizeof(uint32_t), str.data(), len);
        }

        static void serialize_u64(uint64_t val, std::vector<uint8_t>& out) {
            size_t old_size = out.size();
            out.resize(old_size + sizeof(uint64_t));
            std::memcpy(out.data() + old_size, &val, sizeof(uint64_t));
        }

        // --- Deserialization ---

        struct ParsedPacket {
            MsgType type;
            uint64_t request_id;
            const uint8_t* body_ptr; // Pointer into buffer (Zero Copy)
            uint32_t body_len;
        };

        static ParsedPacket parse_header(const uint8_t* buffer, size_t len) {
            if (len < sizeof(PacketHeader)) throw std::runtime_error("Incomplete Header");

            const PacketHeader* h = reinterpret_cast<const PacketHeader*>(buffer);
            if (h->magic != MAGIC) throw std::runtime_error("Invalid Magic");

            if (len < sizeof(PacketHeader) + h->length) throw std::runtime_error("Incomplete Body");

            return ParsedPacket{
                static_cast<MsgType>(h->type),
                h->request_id,
                buffer + sizeof(PacketHeader),
                h->length
            };
        }

        static std::string read_string(const uint8_t*& ptr, const uint8_t* end) {
            if (ptr + sizeof(uint32_t) > end) throw std::runtime_error("Buffer Underflow");

            uint32_t len;
            std::memcpy(&len, ptr, sizeof(uint32_t));
            ptr += sizeof(uint32_t);

            if (ptr + len > end) throw std::runtime_error("Buffer Underflow");

            std::string s(reinterpret_cast<const char*>(ptr), len);
            ptr += len;
            return s;
        }
    };

    // --- Search Specific Packets ---

    struct SearchQuery {
        std::string query;
        uint32_t limit;

        static std::vector<uint8_t> serialize(const SearchQuery& q) {
            std::vector<uint8_t> buf;
            Protocol::serialize_string(q.query, buf);
            Protocol::serialize_u64(q.limit, buf); // u64 for alignment/future
            return buf;
        }

        static SearchQuery deserialize(const uint8_t* data, uint32_t len) {
            const uint8_t* ptr = data;
            const uint8_t* end = data + len;

            SearchQuery q;
            q.query = Protocol::read_string(ptr, end);
            // q.limit = ... (simplified for brevity)
            return q;
        }
    };

} // namespace net
} // namespace aion

#endif // AION_NET_PROTOCOL_H
