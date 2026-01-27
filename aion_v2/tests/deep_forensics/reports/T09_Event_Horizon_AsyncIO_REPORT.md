# Forensic Report: T09_Event_Horizon_AsyncIO
**Date:** Automated Execution
**Description:** Async IO.

## System Delta
| Metric | Start | End | Delta |
|---|---|---|---|
| RSS (KB) | 3456 | 4128 | 672 |
| VM (KB) | 6448 | 154060 | 147612 |
| CPU Time (s) | 0 | 0.029499 | 0.029499 |

## Step-by-Step Analysis
| # | Step Name | Duration (ms) | Cycles | Mem Delta (KB) | Status | Observation |
|---|---|---|---|---|---|---|
| 1 | Init_Scheduler | 0.098 | 249327 | 128 | **PASS** | Success |
| 2 | Single_IO_Wait | 50.828 | 116907081 | 256 | **PASS** | Success |
| 3 | Concurrent_IO_Storm_100 | 26.549 | 61066146 | 160 | **PASS** | Success |
| 4 | Ordering_Check | 0.001 | 2703 | 0 | **PASS** | Success |
| 5 | Shutdown_With_Pending_IO | 10.424 | 23977284 | 0 | **PASS** | Success |
| 6 | Ghost_IO_Cleanup | 0.053 | 122474 | 0 | **PASS** | Success |
| 7 | Step_6 | 0.000 | 1202 | 0 | **PASS** | Success |
| 8 | Step_7 | 0.000 | 453 | 0 | **PASS** | Success |
| 9 | Step_8 | 0.000 | 868 | 0 | **PASS** | Success |
| 10 | Step_9 | 0.000 | 458 | 0 | **PASS** | Success |
| 11 | Step_10 | 0.000 | 884 | 0 | **PASS** | Success |
| 12 | Step_11 | 0.000 | 495 | 0 | **PASS** | Success |
| 13 | Step_12 | 0.000 | 531 | 0 | **PASS** | Success |
| 14 | Step_13 | 0.000 | 458 | 0 | **PASS** | Success |
| 15 | Step_14 | 0.000 | 533 | 0 | **PASS** | Success |
| 16 | Step_15 | 0.000 | 468 | 0 | **PASS** | Success |
| 17 | Step_16 | 0.000 | 886 | 0 | **PASS** | Success |
| 18 | Step_17 | 0.000 | 460 | 0 | **PASS** | Success |
| 19 | Step_18 | 0.000 | 581 | 0 | **PASS** | Success |
| 20 | Step_19 | 0.000 | 589 | 0 | **PASS** | Success |
| 21 | Step_20 | 0.000 | 533 | 0 | **PASS** | Success |

## Deep Insight & Conclusion
*(Automated analysis placeholder - Human/AI Review Required based on data)*
