#include <iostream>
#include <vector>
#include <random>
#include "../../src/core/physics/MaxwellDemon.hpp"

using namespace SpaceConnect::Physics;

void test_thermo_death() {
    std::cout << "[T03] Thermodynamic Death (Starvation)..." << std::endl;
    MaxwellDemon demon;

    std::mt19937 gen(1);
    std::uniform_real_distribution<double> d(-10, 10);

    int accepted = 0;
    for(int i=0; i<10000; ++i) {
        std::vector<double> noise(10);
        for(int j=0; j<10; ++j) noise[j] = d(gen);
        if (demon.inspect(noise)) accepted++;
    }

    std::cout << "  > Accepted Rate: " << (accepted / 100.0) << "%" << std::endl;

    if (accepted == 0) {
        std::cerr << "[CRITIQUE] The Demon starved the system. Threshold too strict." << std::endl;
    }
}

int main() {
    test_thermo_death();
    return 0;
}
