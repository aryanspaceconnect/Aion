# Forensic Report: T05_Cold_Fusion_Ignition
**Date:** Automated Execution
**Description:** Startup latency.

## System Delta
| Metric | Start | End | Delta |
|---|---|---|---|
| RSS (KB) | 3328 | 12544 | 9216 |
| VM (KB) | 6512 | 15296 | 8784 |
| CPU Time (s) | 0.003286 | 0.004321 | 0.001035 |

## Step-by-Step Analysis
| # | Step Name | Duration (ms) | Cycles | Mem Delta (KB) | Status | Observation |
|---|---|---|---|---|---|---|
| 1 | Cold_Boot_Allocators | 0.001 | 27098 | 0 | **PASS** | Success |
| 2 | Cold_Boot_Storage | 0.001 | 3258 | 0 | **PASS** | Success |
| 3 | Hardware_Oracle_Scan | 0.000 | 832 | 0 | **PASS** | Success |
| 4 | PageCache_Ignition | 0.781 | 1796838 | 0 | **PASS** | Success |
| 5 | First_Contact_Latency | 0.069 | 159393 | 128 | **PASS** | Success |
| 6 | Warm_Access_Latency | 0.002 | 4292 | 0 | **PASS** | Success |
| 7 | Region_Discovery_Overhead | 0.332 | 764561 | 0 | **PASS** | Success |
| 8 | Rapid_Warming_100_Pages | 0.606 | 1395269 | 512 | **PASS** | Success |
| 9 | Memory_Saturation_Curve | 0.000 | 1035 | 0 | **PASS** | Success |
| 10 | Preload_Sim_Sequential | 6.805 | 15654534 | 4096 | **PASS** | Success |
| 11 | Preload_Sim_Random | 7.699 | 17712093 | 4096 | **PASS** | Success |
| 12 | Cache_Hit_Ratio_Check | 0.001 | 2110 | 0 | **PASS** | Success |
| 13 | Disk_Fd_Warmup | 0.000 | 729 | 0 | **PASS** | Success |
| 14 | Allocator_Warmup | 0.000 | 1091 | 0 | **PASS** | Success |
| 15 | Thread_Pool_Spinup | 0.000 | 721 | 0 | **PASS** | Success |
| 16 | Shutdown_Latency | 0.736 | 1694579 | 0 | **PASS** | Success |
| 17 | Reboot_Latency | 0.301 | 692572 | 0 | **PASS** | Success |
| 18 | State_Recovery | 0.000 | 1144 | 0 | **PASS** | Success |
| 19 | Final_Tear_Down | 0.018 | 42191 | 0 | **PASS** | Success |
| 20 | Cleanup | 0.000 | 972 | 0 | **PASS** | Success |

## Deep Insight & Conclusion
*(Automated analysis placeholder - Human/AI Review Required based on data)*
