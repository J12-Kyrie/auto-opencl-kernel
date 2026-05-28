# Experiment 8 — 1D NDRange
**Date**: 2026-05-27
**Description**: 1D NDRange instead of 2D — flat work-item space with inline 2D coord computation
**Status**: ACCEPT — NEW BEST

## Results
| Problem Size | Kernel_ms | Stdev_ms | Correct |
|-------------|-----------|----------|---------|
| 320x240 → 448x448 | 0.246 | 0.001 | PASS |
| 640x480 → 448x448 | 0.298 | 0.001 | PASS |
| 1280x720 → 448x448 | 0.431 | 0.001 | PASS |
| 1920x1080 → 448x448 | 0.532 | 0.001 | PASS |

## Key Change
- NDRange: 1D `[dst_w * dst_h]` instead of 2D `[dst_h, dst_w]`
- 2D coords computed inline: `dy = idx / dst_w; dx = idx % dst_w`
- Combined with fused normalization (scale * value + bias)

## Why It Works
1D NDRange allows Adreno 663 to schedule work-items in a flat linear space, avoiding 2D grid overhead. Adjacent work-items process adjacent pixels in the same row, enabling better cache utilization for source reads.
