#pragma once
#include <cstdint>
#include <vector>
#include <string>
#include <cstring>
#include <stdexcept>

namespace Alethea {
namespace IronWire {

// Protocol:
// [Magic: 4B] [Version: 1B] [Type: 1B] [Length: 4B] [Payload: N]
// Magic = "IRON"
// Version = 0x01

constexpr uint8_t MAGIC[] = {'I', 'R', 'O', 'N'};
constexpr uint8_t VERSION = 0x01;

enum class PacketType : uint8_t {
    HANDSHAKE = 0x01,
    PING = 0x02,
    PONG = 0x03,
    COMMAND = 0x10,
    DATA = 0x20
};

struct Packet {
    PacketType type;
    std::vector<uint8_t> payload;

    std::vector<uint8_t> serialize() const {
        std::vector<uint8_t> buffer;
        buffer.reserve(10 + payload.size());

        buffer.insert(buffer.end(), std::begin(MAGIC), std::end(MAGIC));
        buffer.push_back(VERSION);
        buffer.push_back(static_cast<uint8_t>(type));

        uint32_t len = payload.size();
        // Little Endian length
        buffer.push_back(len & 0xFF);
        buffer.push_back((len >> 8) & 0xFF);
        buffer.push_back((len >> 16) & 0xFF);
        buffer.push_back((len >> 24) & 0xFF);

        buffer.insert(buffer.end(), payload.begin(), payload.end());
        return buffer;
    }

    static Packet deserialize(const std::vector<uint8_t>& data) {
        if (data.size() < 10) throw std::runtime_error("Packet too short");

        if (memcmp(data.data(), MAGIC, 4) != 0) throw std::runtime_error("Invalid Magic");
        if (data[4] != VERSION) throw std::runtime_error("Version mismatch");

        Packet p;
        p.type = static_cast<PacketType>(data[5]);

        uint32_t len = data[6] | (data[7] << 8) | (data[8] << 16) | (data[9] << 24);
        if (data.size() < 10 + len) throw std::runtime_error("Incomplete packet");

        p.payload.assign(data.begin() + 10, data.begin() + 10 + len);
        return p;
    }
};

}
}
