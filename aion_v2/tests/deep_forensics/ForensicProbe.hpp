#pragma once

#include <iostream>
#include <vector>
#include <string>
#include <functional>
#include <chrono>
#include <fstream>
#include <iomanip>
#include <sstream>
#include <thread>
#include <atomic>
#include <cstring>
#include <unistd.h>
#include <sys/resource.h>

namespace Aion {
namespace Forensics {

// High-Resolution Timer
class Chronometer {
    using Clock = std::chrono::high_resolution_clock;
    std::chrono::time_point<Clock> start_time;
public:
    void start() { start_time = Clock::now(); }
    double stop() {
        auto end_time = Clock::now();
        return std::chrono::duration<double, std::milli>(end_time - start_time).count();
    }
    // CPU Cycles (Approximate via RDTSC)
    static uint64_t rdtsc() {
        unsigned int lo, hi;
        __asm__ __volatile__ ("rdtsc" : "=a" (lo), "=d" (hi));
        return ((uint64_t)hi << 32) | lo;
    }
};

// System Resources
struct SysStats {
    long rss_kb;
    long vm_kb;
    double cpu_usage;
};

class SystemMonitor {
public:
    static SysStats snapshot() {
        SysStats stats = {0, 0, 0.0};

        // Memory (RSS/VM) from /proc/self/statm
        std::ifstream statm("/proc/self/statm");
        if (statm) {
            long size, resident, share, text, lib, data, dt;
            statm >> size >> resident >> share >> text >> lib >> data >> dt;
            long page_size_kb = sysconf(_SC_PAGESIZE) / 1024;
            stats.vm_kb = size * page_size_kb;
            stats.rss_kb = resident * page_size_kb;
        }

        struct rusage usage;
        if (getrusage(RUSAGE_SELF, &usage) == 0) {
            stats.cpu_usage = (double)usage.ru_utime.tv_sec + (double)usage.ru_utime.tv_usec / 1e6;
        }

        return stats;
    }
};

// The Structure of a Forensic Test Step
struct StepMetric {
    std::string name;
    double duration_ms;
    uint64_t cycles;
    long rss_delta_kb;
    std::string observation;
    bool passed;
};

class ForensicTest {
protected:
    std::string test_name;
    std::string test_description;
    std::vector<StepMetric> metrics;
    std::vector<std::function<void(void)>> steps;
    std::vector<std::string> step_names;

public:
    ForensicTest(std::string name, std::string desc) : test_name(name), test_description(desc) {}

    virtual void Setup() = 0;

    // Register the 20 steps
    void AddStep(std::string name, std::function<void(void)> func) {
        step_names.push_back(name);
        steps.push_back(func);
    }

    void Execute() {
        std::cout << "\n========================================================" << std::endl;
        std::cout << " FORENSIC PROBE: " << test_name << std::endl;
        std::cout << " DESC: " << test_description << std::endl;
        std::cout << "========================================================" << std::endl;

        Setup();

        SysStats initial_stats = SystemMonitor::snapshot();

        for (size_t i = 0; i < steps.size(); ++i) {
            std::cout << " [STEP " << std::setw(2) << (i + 1) << "] " << step_names[i] << "... " << std::flush;

            Chronometer timer;
            SysStats before = SystemMonitor::snapshot();
            uint64_t start_cycles = Chronometer::rdtsc();

            timer.start();
            try {
                steps[i](); // Run the step
                double ms = timer.stop();
                uint64_t end_cycles = Chronometer::rdtsc();
                SysStats after = SystemMonitor::snapshot();

                StepMetric m;
                m.name = step_names[i];
                m.duration_ms = ms;
                m.cycles = end_cycles - start_cycles;
                m.rss_delta_kb = after.rss_kb - before.rss_kb;
                m.passed = true;
                m.observation = "Success";
                metrics.push_back(m);

                std::cout << "OK (" << ms << "ms)" << std::endl;

            } catch (const std::exception& e) {
                 double ms = timer.stop();
                 std::cout << "FAILED (" << e.what() << ")" << std::endl;
                 StepMetric m;
                 m.name = step_names[i];
                 m.duration_ms = ms;
                 m.passed = false;
                 m.observation = std::string("EXCEPTION: ") + e.what();
                 metrics.push_back(m);
            }
        }

        GenerateReport(initial_stats);
    }

    void GenerateReport(SysStats initial) {
        SysStats final_stats = SystemMonitor::snapshot();
        std::string filename = "aion_v2/tests/deep_forensics/reports/" + test_name + "_REPORT.md";
        std::ofstream report(filename);

        report << "# Forensic Report: " << test_name << "\n";
        report << "**Date:** " << "Automated Execution" << "\n";
        report << "**Description:** " << test_description << "\n\n";

        report << "## System Delta\n";
        report << "| Metric | Start | End | Delta |\n";
        report << "|---|---|---|---|\n";
        report << "| RSS (KB) | " << initial.rss_kb << " | " << final_stats.rss_kb << " | " << (final_stats.rss_kb - initial.rss_kb) << " |\n";
        report << "| VM (KB) | " << initial.vm_kb << " | " << final_stats.vm_kb << " | " << (final_stats.vm_kb - initial.vm_kb) << " |\n";
        report << "| CPU Time (s) | " << initial.cpu_usage << " | " << final_stats.cpu_usage << " | " << (final_stats.cpu_usage - initial.cpu_usage) << " |\n\n";

        report << "## Step-by-Step Analysis\n";
        report << "| # | Step Name | Duration (ms) | Cycles | Mem Delta (KB) | Status | Observation |\n";
        report << "|---|---|---|---|---|---|---|\n";

        for (size_t i = 0; i < metrics.size(); ++i) {
            const auto& m = metrics[i];
            report << "| " << (i + 1) << " | "
                   << m.name << " | "
                   << std::fixed << std::setprecision(3) << m.duration_ms << " | "
                   << m.cycles << " | "
                   << m.rss_delta_kb << " | "
                   << (m.passed ? "**PASS**" : "**FAIL**") << " | "
                   << m.observation << " |\n";
        }

        report << "\n## Deep Insight & Conclusion\n";
        report << "*(Automated analysis placeholder - Human/AI Review Required based on data)*\n";
        report.close();
        std::cout << "[Report Generated] " << filename << std::endl;
    }
};

} // namespace Forensics
} // namespace Aion
