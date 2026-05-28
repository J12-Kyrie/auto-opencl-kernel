# Experiment 11 — __restrict + #pragma unroll + loop channels
**Date**: 2026-05-27
**Description**: Added __restrict pointers, #pragma unroll, loop-based channel processing
**Status**: ACCEPT — NEW BEST

## Results
| Problem Size | Kernel_ms | Stdev_ms | Correct |
|-------------|-----------|----------|---------|
| 320x240 → 448x448 | 0.218 | 0.001 | PASS |
| 640x480 → 448x448 | 0.260 | 0.001 | PASS |
| 1280x720 → 448x448 | 0.396 | 0.001 | PASS |
| 1920x1080 → 448x448 | 0.518 | 0.001 | PASS |

## Key Changes
- `__restrict` on src and dst pointers
- `#pragma unroll` on channel loop
- Loop-based R/G/B processing (compiler unrolls to 3 separate paths)
- Precomputed row offsets and column offsets
