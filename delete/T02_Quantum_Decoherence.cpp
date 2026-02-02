#include <iostream>
#include <vector>
#include <cmath>
#include "../../src/core/physics/QuantumManifold.hpp"

using namespace SpaceConnect::Physics;

void test_decoherence() {
    std::cout << "[T02] Quantum Decoherence (Numeric Stability)..." << std::endl;
    QuantumManifold qm(3);

    // Inject Zero Vector
    std::vector<double> zero = {0.0, 0.0, 0.0};
    qm.inject_data(zero);

    // Inject Near-Zero
    std::vector<double> near_zero = {1e-9, 1e-9, 1e-9};
    qm.inject_data(near_zero);

    // Check for NaNs
    auto& states = qm.get_states();
    for (const auto& k : states) {
        if (std::isnan(k[0].real())) {
            std::cerr << "[CRITIQUE] NaN detected. Normalization failed on small vectors." << std::endl;
            return;
        }
    }
    std::cout << "  > Quantum States stable." << std::endl;
}

int main() {
    test_decoherence();
    return 0;
}
