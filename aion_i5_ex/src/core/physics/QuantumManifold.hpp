#pragma once

#include <vector>
#include <complex>
#include <cmath>
#include <iostream>
#include <random>

namespace SpaceConnect {
namespace Physics {

// Quantum State |psi>
using Complex = std::complex<double>;
using Ket = std::vector<Complex>;

class QuantumManifold {
    std::vector<Ket> states;
    int dimensions;

public:
    QuantumManifold(int dim) : dimensions(dim) {}

    // Normalize to ensure <psi|psi> = 1
    void normalize(Ket& k) {
        double norm = 0;
        for(auto& c : k) norm += std::norm(c);
        norm = std::sqrt(norm);
        for(auto& c : k) c /= norm;
    }

    void inject_data(const std::vector<double>& raw_features) {
        Ket k(dimensions);
        for(size_t i=0; i<raw_features.size() && i<dimensions; ++i) {
            // Encode feature amplitude
            k[i] = Complex(raw_features[i], 0);
        }
        normalize(k);
        states.push_back(k);
    }

    // Fidelity F(rho, sigma) = |<psi|phi>|^2
    double measure_fidelity(const Ket& a, const Ket& b) {
        Complex dot = 0;
        for(size_t i=0; i<a.size(); ++i) {
            dot += std::conj(a[i]) * b[i];
        }
        return std::norm(dot); // Probability of transition
    }

    // Von Neumann Entropy S = -Sum(|c_i|^2 log |c_i|^2) in basis?
    // Strictly, S(rho) = 0 for pure states.
    // We treat the *collection* as a mixed state rho = Sum p_i |psi><psi|
    // For simplicity, we calculate "System Entropy" as the spread of the states on the Bloch sphere (mocked).
    double measure_system_entropy() {
        // Mock: Average distance from mean state
        Ket mean(dimensions, 0);
        for(const auto& s : states) {
            for(int i=0; i<dimensions; ++i) mean[i] += s[i];
        }
        normalize(mean); // The "Average" concept

        double entropy = 0;
        for(const auto& s : states) {
            double fidelity = measure_fidelity(s, mean);
            // Higher fidelity = lower entropy (closer to mean)
            // S ~ -log(Fidelity)
            if (fidelity > 0.0001)
                entropy -= std::log(fidelity);
        }
        return entropy;
    }

    std::vector<Ket>& get_states() { return states; }
};

}
}
