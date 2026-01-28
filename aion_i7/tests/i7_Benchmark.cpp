#include <iostream>
#include <chrono>
#include <atomic>
#include "../../aion_i6/src/core/concurrency/WorkStealingScheduler.hpp"
#include "../src/core/concurrency/OptimizedScheduler.hpp"

using namespace Aion;

void benchmark() {
    std::cout << "=== AION i6 vs i7 Benchmark (1 Million Tasks) ===" << std::endl;

    int TASKS = 1000000;

    // i6
    {
        I6::Concurrency::WorkStealingScheduler s6;
        auto start = std::chrono::high_resolution_clock::now();
        for(int i=0; i<TASKS; ++i) s6.submit([](){ volatile int x=1; });
        s6.wait_all();
        auto end = std::chrono::high_resolution_clock::now();
        std::cout << "i6 (Standard): " << std::chrono::duration_cast<std::chrono::milliseconds>(end-start).count() << "ms" << std::endl;
    }

    // i7
    {
        I7::Concurrency::OptimizedScheduler s7;
        auto start = std::chrono::high_resolution_clock::now();
        for(int i=0; i<TASKS; ++i) s7.submit([](){ volatile int x=1; });
        s7.wait_all();
        auto end = std::chrono::high_resolution_clock::now();
        std::cout << "i7 (Aligned):  " << std::chrono::duration_cast<std::chrono::milliseconds>(end-start).count() << "ms" << std::endl;
    }
}

int main() {
    benchmark();
    return 0;
}
