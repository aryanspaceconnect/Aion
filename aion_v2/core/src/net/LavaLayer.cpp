#include <vector>
#include <cstdint>
#include <cstring>
#include <iostream>
#include <algorithm>

namespace Aion {
namespace Defense {

struct ClientRequest {
    uint64_t page_id;
    bool is_new_session;
    int frequency; // Requests per second
    std::string ip_address;
};

class LavaLayer {
private:
    static constexpr uint64_t FAKE_PAGE_MAGIC = 0xDEADBEEFCAFEBABE;

public:
    // Check if a request is suspicious.
    bool is_suspicious(const ClientRequest& req) {
        // Heuristic 1: Sequential Page Scanning (Reconnaissance)
        // A real user jumps around via links. A bot scans 10, 11, 12...
        // Simplified check: multiples of 10 on new sessions are suspicious in this model.
        if (req.page_id % 10 == 0 && req.is_new_session) return true;

        // Heuristic 2: High-frequency requests from single IP (DDoS)
        if (req.frequency > 100) return true;

        return false;
    }

    // Generate a fake, expensive-to-parse response (The Lava)
    std::vector<uint8_t> generate_lava() {
        std::cout << "[LavaLayer] Generating Radioactive Honey for Attacker..." << std::endl;

        // Return 4KB of structured, valid-looking garbage.
        std::vector<uint8_t> lava(4096);

        // Fill with "Radioactive" pattern (0xFF)
        std::fill(lava.begin(), lava.end(), 0xFF);

        // Mark it so we know it if they try to ingest it back (Lava Injection)
        std::memcpy(lava.data(), &FAKE_PAGE_MAGIC, 8);

        // Add entropy to waste attacker's compression/analysis resources
        for(int i=8; i<4096; i+=16) {
            lava[i] = (uint8_t)(i % 255);
        }

        return lava;
    }
};

} // namespace Defense
} // namespace Aion
