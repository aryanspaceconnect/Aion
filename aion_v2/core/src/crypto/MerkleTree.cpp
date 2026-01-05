#include <iostream>
#include <string>
#include <vector>
#include <functional>
#include <sstream>
#include <iomanip>

namespace Aion {
namespace Crypto {

// Simple SHA-256 simulation for prototype (Rolling Hash)
inline std::string sha256_sim(const std::string& input) {
    std::hash<std::string> hasher;
    size_t hash = hasher(input);
    std::stringstream ss;
    ss << std::hex << hash;
    return ss.str();
}

class MerkleTree {
private:
    std::vector<std::string> leaves;
    std::string root_hash;

public:
    void add_leaf(const std::string& data) {
        leaves.push_back(sha256_sim(data));
        recalculate_root();
    }

    std::string get_root() const {
        return root_hash;
    }

    // Verify if a transaction is part of the immutable history
    bool verify(const std::string& data, const std::vector<std::string>& proof) {
        // Verification logic would go here
        // For prototype, we just check if it's in leaves
        std::string target = sha256_sim(data);
        for(const auto& l : leaves) {
            if (l == target) return true;
        }
        return false;
    }

private:
    void recalculate_root() {
        if (leaves.empty()) {
            root_hash = "";
            return;
        }

        std::vector<std::string> current_layer = leaves;
        while (current_layer.size() > 1) {
            std::vector<std::string> next_layer;
            for (size_t i = 0; i < current_layer.size(); i += 2) {
                std::string left = current_layer[i];
                std::string right = (i + 1 < current_layer.size()) ? current_layer[i+1] : left;
                next_layer.push_back(sha256_sim(left + right));
            }
            current_layer = next_layer;
        }
        root_hash = current_layer[0];
    }
};

} // namespace Crypto
} // namespace Aion
