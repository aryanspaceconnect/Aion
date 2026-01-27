# Forensic Report: T12_Memetic_Virality_Graph
**Date:** Automated Execution
**Description:** Graph propagation.

## System Delta
| Metric | Start | End | Delta |
|---|---|---|---|
| RSS (KB) | 3456 | 4224 | 768 |
| VM (KB) | 6464 | 6728 | 264 |
| CPU Time (s) | 0 | 0.004779 | 0.004779 |

## Step-by-Step Analysis
| # | Step Name | Duration (ms) | Cycles | Mem Delta (KB) | Status | Observation |
|---|---|---|---|---|---|---|
| 1 | Init_Graph | 0.001 | 25204 | 0 | **PASS** | Success |
| 2 | Create_Nodes | 0.005 | 12018 | 0 | **PASS** | Success |
| 3 | Link_Dependent_to_Dependency | 0.003 | 7043 | 0 | **PASS** | Success |
| 4 | Propagate_Signal | 0.015 | 34070 | 0 | **PASS** | Success |
| 5 | Verify_Pressure_Transmission | 0.055 | 34070 | 0 | **FAIL** | EXCEPTION: Flow fail |
| 6 | Cycle_Detection | 0.022 | 51185 | 0 | **PASS** | Success |
| 7 | Large_FanOut_Stress | 4.895 | 11259905 | 256 | **PASS** | Success |
| 8 | Tear_Down | 0.213 | 489661 | 0 | **PASS** | Success |
| 9 | Step_8 | 0.000 | 1120 | 0 | **PASS** | Success |
| 10 | Step_9 | 0.000 | 552 | 0 | **PASS** | Success |
| 11 | Step_10 | 0.000 | 533 | 0 | **PASS** | Success |
| 12 | Step_11 | 0.000 | 514 | 0 | **PASS** | Success |
| 13 | Step_12 | 0.000 | 534 | 0 | **PASS** | Success |
| 14 | Step_13 | 0.000 | 828 | 0 | **PASS** | Success |
| 15 | Step_14 | 0.000 | 596 | 0 | **PASS** | Success |
| 16 | Step_15 | 0.000 | 537 | 0 | **PASS** | Success |
| 17 | Step_16 | 0.000 | 506 | 0 | **PASS** | Success |
| 18 | Step_17 | 0.000 | 497 | 0 | **PASS** | Success |
| 19 | Step_18 | 0.000 | 561 | 0 | **PASS** | Success |
| 20 | Step_19 | 0.000 | 529 | 0 | **PASS** | Success |
| 21 | Step_20 | 0.000 | 565 | 0 | **PASS** | Success |

## Deep Insight & Conclusion
*(Automated analysis placeholder - Human/AI Review Required based on data)*
