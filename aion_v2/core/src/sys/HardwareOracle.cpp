#include <iostream>
#include <fstream>
#include <vector>
#include <string>
#include <thread>
#include <regex>
#include <unistd.h>
#include <sys/sysinfo.h>

namespace Aion {
namespace Sys {

struct CacheInfo {
    int level;
    size_t size_kb;
    int associativity;
    size_t line_size;
};

struct DiskInfo {
    std::string model;
    bool is_ssd;
    size_t iops_estimate;
};

struct HardwareProfile {
    int cpu_cores_logical;
    int cpu_cores_physical;
    size_t total_ram_mb;
    std::vector<CacheInfo> caches;
    bool has_avx2;
    bool has_avx512;
    std::vector<DiskInfo> disks;
};

class HardwareOracle {
public:
    static HardwareProfile scan() {
        HardwareProfile profile;
        profile.cpu_cores_logical = std::thread::hardware_concurrency();
        profile.cpu_cores_physical = get_physical_cores();
        profile.total_ram_mb = get_total_ram();
        profile.caches = detect_caches();
        profile.has_avx2 = check_cpu_flag("avx2");
        profile.has_avx512 = check_cpu_flag("avx512");
        profile.disks = detect_disks();
        return profile;
    }

    static void print_report(const HardwareProfile& p) {
        std::cout << "[HardwareOracle] System Conscious." << std::endl;
        std::cout << "  > CPU: " << p.cpu_cores_physical << " Phys / " << p.cpu_cores_logical << " Log" << std::endl;
        std::cout << "  > RAM: " << p.total_ram_mb << " MB" << std::endl;
        std::cout << "  > ISA: " << (p.has_avx512 ? "AVX-512" : (p.has_avx2 ? "AVX2" : "SSE4.2")) << std::endl;
        for (const auto& c : p.caches) {
            std::cout << "  > Cache L" << c.level << ": " << c.size_kb << "KB (Line: " << c.line_size << "B)" << std::endl;
        }
    }

private:
    static int get_physical_cores() {
        // Simplified heuristic
        std::ifstream cpuinfo("/proc/cpuinfo");
        std::string line;
        int cores = 0;
        std::vector<std::string> core_ids;
        while (std::getline(cpuinfo, line)) {
            if (line.find("core id") != std::string::npos) {
                 core_ids.push_back(line);
            }
        }
        // If unique core IDs found, count them. Otherwise fallback.
        // In a container, this might be misleading, so we default to logical/2 if fails.
        return core_ids.empty() ? std::thread::hardware_concurrency() / 2 : core_ids.size();
    }

    static size_t get_total_ram() {
        struct sysinfo info;
        sysinfo(&info);
        return info.totalram / 1024 / 1024;
    }

    static bool check_cpu_flag(const std::string& flag) {
        std::ifstream cpuinfo("/proc/cpuinfo");
        std::string line;
        while (std::getline(cpuinfo, line)) {
            if (line.find("flags") != std::string::npos) {
                return line.find(flag) != std::string::npos;
            }
        }
        return false;
    }

    static std::vector<CacheInfo> detect_caches() {
        std::vector<CacheInfo> caches;
        // In a real implementation, we would walk /sys/devices/system/cpu/cpu0/cache/
        // For this environment, we simulate detection or try to read if available.
        // Attempting to read index0 (L1), index2 (L2), index3 (L3)

        for (int i = 0; i < 4; i++) {
            std::string path = "/sys/devices/system/cpu/cpu0/cache/index" + std::to_string(i) + "/";
            std::ifstream size_f(path + "size");
            std::ifstream level_f(path + "level");

            if (size_f.good() && level_f.good()) {
                CacheInfo c;
                int level;
                std::string size_str;
                level_f >> level;
                size_f >> size_str; // e.g. "32K"

                c.level = level;
                c.size_kb = std::stoi(size_str);
                c.line_size = 64; // Standard assumption if coherency_line_size not readable
                c.associativity = 8; // Standard assumption
                caches.push_back(c);
            }
        }
        return caches;
    }

    static std::vector<DiskInfo> detect_disks() {
        // Simple heuristic: Rotational vs Non-Rotational
        std::vector<DiskInfo> disks;
        // Checking sda, vda, nvme0n1
        std::vector<std::string> candidates = {"sda", "vda", "nvme0n1"};

        for (const auto& dev : candidates) {
            std::string path = "/sys/block/" + dev + "/queue/rotational";
            std::ifstream rot_f(path);
            if (rot_f.good()) {
                int rotational;
                rot_f >> rotational;
                DiskInfo d;
                d.model = dev;
                d.is_ssd = (rotational == 0);
                d.iops_estimate = d.is_ssd ? 100000 : 150;
                disks.push_back(d);
            }
        }
        return disks;
    }
};

} // namespace Sys
} // namespace Aion
