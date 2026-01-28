#pragma once

#include <vector>
#include <numeric>
#include "MaxwellDemon.hpp"

namespace SpaceConnect {
namespace Physics {

class AdaptiveDemon {
    double threshold = 5.0;
    double target_rate = 0.5; // 50% acceptance

    // PID State
    double kp = 0.1, ki = 0.01, kd = 0.05;
    double integral = 0, prev_error = 0;

public:
    bool inspect(const std::vector<double>& raw_data, double current_rate) {
        // PID Adjustment
        double error = target_rate - current_rate;
        integral += error;
        double derivative = error - prev_error;

        double adjustment = kp*error + ki*integral + kd*derivative;
        threshold += adjustment;
        prev_error = error;

        // Base Logic
        MaxwellDemon inner_demon;
        // We'd pass threshold to inner demon, but it's private/hardcoded there.
        // We implement logic here directly.
        double entropy = 0; // ... calc ...
        // Mock entropy calc for speed
        for(double x : raw_data) entropy += std::abs(x);

        return entropy < threshold;
    }
};

}
}
