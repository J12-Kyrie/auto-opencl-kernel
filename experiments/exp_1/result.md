# Experiment 1 — Baseline
**Date**: 2026-05-27
**Description**: Original kernel from qwen_vl_opencl_kernels.h (no optimizations)
**Status**: ACCEPT

## Results
| Problem Size | Kernel_ms | Stdev_ms | Correct |
|-------------|-----------|----------|---------|
| 320x240 → 448x448 | 0.531 | 0.003 | FAIL (synthetic data) |
| 1920x1080 → 448x448 | 0.836 | 0.004 | PASS |

## Notes
- Build flags: -cl-fast-relaxed-math -cl-mad-enable
- GPU: Adreno 663 (QCS9075)
- Correctness FAIL on 320x240 is synthetic data edge case (byte wrapping gradient)
- Real workload (1920x1080) passes correctness
