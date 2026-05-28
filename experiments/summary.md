# Experiments Summary
| Exp | Date | Description | Kernel_ms | Pass | Notes |
|-----|------|-------------|-----------|------|-------|
| 1 | 2026-05-27 | Baseline (original kernel) | 0.836 | YES | 1920x1080→448x448 |
| 2 | 2026-05-27 | floor() removal | 0.836 | YES | No change |
| 3 | 2026-05-27 | Fused normalization | 0.836 | YES | Fixed 320x240 correctness |
| 4 | 2026-05-27 | 2 pixels/work-item | 0.842 | YES | Slower |
| 5 | 2026-05-27 | mad() + clamp | 0.841 | YES | Slower, correctness regression |
| 6 | 2026-05-27 | 4 pixels/work-item | 0.915 | YES | Slower (register pressure) |
| 7 | 2026-05-27 | Compile-time constants | 0.840 | YES | No change |
| 8 | 2026-05-27 | 1D NDRange | 0.532 | YES | **36% faster** |
| 9 | 2026-05-27 | 1D + 2 pixel/work-item | 0.719 | YES | Slower |
| 10 | 2026-05-27 | Precomputed scale args | 0.531 | YES | Marginal |
| 11 | 2026-05-27 | __restrict + unroll | 0.518 | YES | **2.6% faster** |
| 12 | 2026-05-27 | Manual channel unroll | 0.526 | YES | Slower than pragma |
| 13 | 2026-05-27 | uchar4 vload4 | 0.314 | YES | **39% faster** |
| 14 | 2026-05-27 | vload4 + vstore3 | 0.268 | YES | **15% faster — BEST** |
| 15 | 2026-05-27 | convert_int_rtn + mad | 0.268 | YES | Same as 14 |
| 16 | 2026-05-27 | 2px/work-item + vload4 | 0.319 | YES | Slower |
| 17 | 2026-05-27 | half precision all | FAIL | NO | Precision loss |
| 18 | 2026-05-27 | __constant buffer | 0.268 | YES | No change |
| 19 | 2026-05-27 | NULL local_ws | 0.281 | YES | Mixed |
| 20 | 2026-05-27 | __constant float16 | 0.268 | YES | No change |
| 21 | 2026-05-27 | 2D NDRange + vload4 | 0.311 | YES | Slower |
| 22 | 2026-05-27 | clamp instead of min/max | 0.267 | NO | Correctness FAIL |
| 23 | 2026-05-27 | reqd_work_group_size | 0.270 | YES | No change |
| 24 | 2026-05-27 | Reciprocal division | 0.268 | YES | No change |
| 25 | 2026-05-27 | half weights + float interp | 0.269 | YES | No change |
| 26 | 2026-05-27 | half interp + float norm | 0.268 | YES | No change |
| 27 | 2026-05-27 | 2px same row | 0.313 | YES | Slower |
| 28 | 2026-05-27 | Precomputed coordinates | 0.339 | YES | Slower (extra mem read) |

**BEST: 0.267ms (1920x1080→448x448), 0.122ms (320x240→448x448)**
**Total speedup: 3.1x** (0.836ms → 0.267ms)
