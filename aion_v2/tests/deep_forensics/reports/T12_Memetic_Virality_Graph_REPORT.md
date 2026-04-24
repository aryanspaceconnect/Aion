# Forensic Report: T12_Memetic_Virality_Graph
**Date:** Automated Execution
**Description:** Graph propagation.

## System Delta
| Metric | Start | End | Delta |
|---|---|---|---|
| RSS (KB) | 3328 | 4096 | 768 |
| VM (KB) | 6400 | 6664 | 264 |
| CPU Time (s) | 0.002672 | 0.004088 | 0.001416 |

## Step-by-Step Analysis
| # | Step Name | Duration (ms) | Cycles | Mem Delta (KB) | Status | Observation |
|---|---|---|---|---|---|---|
| 1 | Init_Graph | 0.000 | 20723 | 0 | **PASS** | Success |
| 2 | Create_Nodes | 0.002 | 4058 | 0 | **PASS** | Success |
| 3 | Link_Dependent_to_Dependency | 0.001 | 2597 | 0 | **PASS** | Success |
| 4 | Propagate_Signal | 0.002 | 5642 | 0 | **PASS** | Success |
| 5 | Verify_Pressure_Transmission | 0.050 | 0 | 0 | **FAIL** | EXCEPTION: Flow fail |
| 6 | Cycle_Detection | 0.004 | 9041 | 0 | **PASS** | Success |
| 7 | Large_FanOut_Stress | 0.759 | 1745776 | 256 | **PASS** | Success |
| 8 | Tear_Down | 0.047 | 107878 | 0 | **PASS** | Success |
| 9 | Step_8 | 0.000 | 278 | 0 | **PASS** | Success |
| 10 | Step_9 | 0.000 | 232 | 0 | **PASS** | Success |
| 11 | Step_10 | 0.000 | 194 | 0 | **PASS** | Success |
| 12 | Step_11 | 0.000 | 234 | 0 | **PASS** | Success |
| 13 | Step_12 | 0.000 | 196 | 0 | **PASS** | Success |
| 14 | Step_13 | 0.000 | 240 | 0 | **PASS** | Success |
| 15 | Step_14 | 0.000 | 191 | 0 | **PASS** | Success |
| 16 | Step_15 | 0.000 | 219 | 0 | **PASS** | Success |
| 17 | Step_16 | 0.000 | 180 | 0 | **PASS** | Success |
| 18 | Step_17 | 0.000 | 192 | 0 | **PASS** | Success |
| 19 | Step_18 | 0.000 | 192 | 0 | **PASS** | Success |
| 20 | Step_19 | 0.000 | 190 | 0 | **PASS** | Success |
| 21 | Step_20 | 0.000 | 178 | 0 | **PASS** | Success |

## Deep Insight & Conclusion
*(Automated analysis placeholder - Human/AI Review Required based on data)*
