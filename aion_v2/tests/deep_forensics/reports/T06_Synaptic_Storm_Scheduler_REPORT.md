# Forensic Report: T06_Synaptic_Storm_Scheduler
**Date:** Automated Execution
**Description:** Scheduler stress.

## System Delta
| Metric | Start | End | Delta |
|---|---|---|---|
| RSS (KB) | 3456 | 112808 | 109352 |
| VM (KB) | 6480 | 262316 | 255836 |
| CPU Time (s) | 0.00343 | 0.303403 | 0.299973 |

## Step-by-Step Analysis
| # | Step Name | Duration (ms) | Cycles | Mem Delta (KB) | Status | Observation |
|---|---|---|---|---|---|---|
| 1 | Init_Scheduler | 0.151 | 371714 | 128 | **PASS** | Success |
| 2 | Spawn_Single_Fiber | 11.240 | 25854558 | 384 | **PASS** | Success |
| 3 | Context_Switch_Latency | 39.171 | 90095634 | 128 | **PASS** | Success |
| 4 | Stack_Overflow_Probe | 61.268 | 90095634 | 128 | **FAIL** | EXCEPTION: Overflow |
| 5 | Massive_Spawn_10k | 610.135 | 1403311803 | 649388 | **PASS** | Success |
| 6 | IO_Wait_Saturation | 197.820 | 454987501 | -541060 | **PASS** | Success |
| 7 | Ping_Pong_Yield | 4.056 | 9330465 | 0 | **PASS** | Success |
| 8 | Zombie_Fiber_Leak_Check | 0.063 | 146039 | 0 | **PASS** | Success |
| 9 | Thread_Migration_Sim | 0.000 | 1386 | 0 | **PASS** | Success |
| 10 | Scheduler_Tear_Down | 0.090 | 207094 | 0 | **PASS** | Success |
| 11 | Stress_10 | 0.000 | 1368 | 0 | **PASS** | Success |
| 12 | Stress_11 | 0.000 | 834 | 0 | **PASS** | Success |
| 13 | Stress_12 | 0.000 | 658 | 0 | **PASS** | Success |
| 14 | Stress_13 | 0.000 | 742 | 0 | **PASS** | Success |
| 15 | Stress_14 | 0.000 | 623 | 0 | **PASS** | Success |
| 16 | Stress_15 | 0.000 | 1338 | 0 | **PASS** | Success |
| 17 | Stress_16 | 0.000 | 631 | 0 | **PASS** | Success |
| 18 | Stress_17 | 0.000 | 751 | 0 | **PASS** | Success |
| 19 | Stress_18 | 0.000 | 654 | 0 | **PASS** | Success |
| 20 | Stress_19 | 0.000 | 698 | 0 | **PASS** | Success |
| 21 | Stress_20 | 0.000 | 613 | 0 | **PASS** | Success |

## Deep Insight & Conclusion
*(Automated analysis placeholder - Human/AI Review Required based on data)*
