#include <string>
#include <unordered_map>
#include <vector>
#include <algorithm>
#include <iostream>

namespace Aion {
namespace Core {

enum class StorageTier {
    HOT_RAM,    // L1/L2/RAM - Instant
    WARM_SSD,   // NVMe - Fast
    COLD_HDD    // Spinner - Slow
};

struct DataPacket {
    std::string id;
    std::string source; // e.g., "twitter.com", "unknown_blog.xyz"
    double trust_score; // 0.0 to 1.0
    StorageTier current_tier;
};

class TrustGravity {
private:
    std::unordered_map<std::string, double> domain_trust_map;

public:
    TrustGravity() {
        // Initialize axiomatic trust anchors
        domain_trust_map["twitter.com"] = 0.95;
        domain_trust_map["wikipedia.org"] = 0.99;
        domain_trust_map["github.com"] = 0.90;
        domain_trust_map["localhost"] = 1.0;
    }

    // The Physics Engine: Calculates where data should physically settle
    void apply_gravity(DataPacket& packet) {
        // 1. Resolve Trust
        auto it = domain_trust_map.find(packet.source);
        if (it != domain_trust_map.end()) {
            packet.trust_score = it->second;
        } else {
            // Default distrust for unknown
            packet.trust_score = 0.1;
        }

        // 2. Apply "Mass"
        // High trust = High Mass = Pulled towards the center (HOT_RAM)
        // Low trust = Low Mass = Floats to periphery (COLD_HDD)

        if (packet.trust_score > 0.8) {
            packet.current_tier = StorageTier::HOT_RAM;
        } else if (packet.trust_score > 0.4) {
            packet.current_tier = StorageTier::WARM_SSD;
        } else {
            packet.current_tier = StorageTier::COLD_HDD;
        }

        // In a real system, this triggers the RegionManager to move the bytes
        // std::cout << "[TrustGravity] " << packet.id << " (" << packet.source << ") settled in " << (int)packet.current_tier << std::endl;
    }

    void reinforce_trust(const std::string& source, double delta) {
        domain_trust_map[source] = std::clamp(domain_trust_map[source] + delta, 0.0, 1.0);
    }
};

} // namespace Core
} // namespace Aion
