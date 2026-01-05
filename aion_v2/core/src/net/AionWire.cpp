#include <vector>
#include <string>
#include <iostream>
#include <set>
#include <mutex>

namespace Aion {
namespace Net {

// Binary Packet Structure (Simulated Protobuf)
struct AionPacket {
    uint32_t magic;      // 0xA109
    uint64_t nonce;      // Replay Protection
    uint32_t payload_len;
    std::vector<uint8_t> payload; // Wasm Bytecode

    bool is_valid_format() const {
        return magic == 0xA109 && payload.size() == payload_len;
    }
};

class AionWire {
private:
    std::set<std::string> blacklisted_ips;
    std::set<uint64_t> seen_nonces;
    std::mutex state_mutex;

public:
    // Returns 0 on success, -1 on Drop/Blackhole
    int handle_packet(const std::string& ip, const AionPacket& packet) {
        std::lock_guard<std::mutex> lock(state_mutex);

        // 1. Check Blacklist
        if (blacklisted_ips.count(ip)) {
            // SILENT DROP (Blackhole)
            return -1;
        }

        // 2. Binary Protocol Enforcement (No HTTP/Text)
        if (!packet.is_valid_format()) {
            std::cout << "[AionWire] Invalid Protocol from " << ip << ". BLACKHOLING." << std::endl;
            blacklisted_ips.insert(ip);
            return -1;
        }

        // 3. Replay Defense
        if (seen_nonces.count(packet.nonce)) {
            std::cout << "[AionWire] Replay Detected from " << ip << ". BLACKHOLING." << std::endl;
            blacklisted_ips.insert(ip);
            return -1;
        }
        seen_nonces.insert(packet.nonce);

        return 0; // Accept
    }

    // Simulate parsing raw bytes to packet
    static bool deserialize(const std::vector<uint8_t>& raw, AionPacket& out) {
        if (raw.size() < 16) return false; // Header size

        // Quick/Dirty deserialization for protoype
        // In real life: Protobuf parse
        // Here check for "HTTP" text signatures
        std::string s(raw.begin(), raw.end());
        if (s.find("GET /") != std::string::npos || s.find("SELECT") != std::string::npos) {
            return false; // Reject Text
        }

        // Assume valid binary structure for test
        out.magic = 0xA109;
        out.nonce = *(uint64_t*)(raw.data() + 4);
        out.payload_len = raw.size() - 12;
        out.payload.assign(raw.begin() + 12, raw.end());
        return true;
    }
};

} // namespace Net
} // namespace Aion
