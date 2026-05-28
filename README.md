# resize-bilinear-normalized — OpenCL Kernel Optimization

Optimized fused bilinear resize + ImageNet normalization kernel for **Qualcomm Adreno 663 (QCS9075)**.

## Performance Results

### CPU vs GPU Comparison

| Source Resolution | CPU (ms) | GPU (ms) | Speedup | Correct |
|---|---|---|---|---|
| 320x240 to 448x448 | 4.021 | 0.125 | **32.1x** | PASS |
| 640x480 to 448x448 | 6.451 | 0.178 | **36.3x** | PASS |
| 1280x720 to 448x448 | 6.466 | 0.207 | **31.3x** | PASS |
| 1920x1080 to 448x448 | 6.211 | 0.268 | **23.2x** | PASS |

- CPU: single-threaded C++ reference implementation
- GPU: OpenCL kernel on Adreno 663, kernel-only time (excludes H2D/D2H transfers)
- Correctness: max absolute difference < 0.01 vs CPU baseline

### Optimization Progression (1920x1080 to 448x448)

| Step | Technique | Time (ms) | Improvement |
|---|---|---|---|
| Baseline | Original 2D NDRange kernel | 0.836 | -- |
| +1D NDRange | 1D grid with inline 2D coord | 0.532 | **36%** |
| +restrict/unroll | `__restrict` + `#pragma unroll` | 0.518 | **2.6%** |
| +vload4 | Vectorized `uchar4` loads | 0.314 | **39%** |
| +vstore3 | Vectorized `float3` store | 0.268 | **15%** |

**Total speedup: 3.1x (0.836ms to 0.268ms)**

### All Resolutions (Best Kernel)

| Source | Target | Time (ms) | Stdev (ms) |
|---|---|---|---|
| 320x240 | 448x448 | 0.122 | 0.002 |
| 640x480 | 448x448 | 0.175 | 0.001 |
| 1280x720 | 448x448 | 0.206 | 0.001 |
| 1920x1080 | 448x448 | 0.268 | 0.002 |

## Target Platform

- Device: IQ9 / Qualcomm QCS9075
- GPU: Adreno 663
- Runtime: OpenCL 3.0
- Max WG: 1024

## Kernel Description

`resize_bilinear_normalized` performs bilinear interpolation resize from any source resolution to 448x448, fused with ImageNet normalization (mean subtraction + std division) in a single pass.

**Arguments:** src (uchar buffer), dst (float buffer), src dimensions, dst dimensions, scale factors, normalization scale/bias per channel (precomputed as `inv_std/255` and `-mean*inv_std`).

## Key Optimization Techniques

### 1. 1D NDRange (36% faster)
Adreno 663 has hidden overhead for 2D grid dispatch. Using a 1D NDRange with inline `dy = idx / dst_width; dx = idx % dst_width` is significantly faster.

### 2. Vectorized I/O (54% combined)
Despite being a scalar GPU, Adreno 663 benefits from vectorized memory access:
- `vload4` for reading 4 bytes (RGB+pad) per pixel
- `vstore3` for writing 3 floats (CHW) per pixel

### 3. __restrict + #pragma unroll (2.6%)
Helps compiler eliminate pointer aliasing and unroll the bilinear interpolation.

### 4. Fused Normalization
Instead of separate `(x/255 - mean) * inv_std`, precompute `scale = inv_std/255` and `bias = -mean * inv_std` to get `x * scale + bias` -- two MAD operations.

## Dead Ends (What NOT to Try)

| Technique | Result | Reason |
|---|---|---|
| half precision (fp16) | FAIL | Precision loss too high for normalization |
| Multiple pixels/work-item | Slower | Register pressure on Adreno |
| __constant memory | No change | Small param set fits in registers |
| clamp(x, 0, w-2) | FAIL | Breaks bilinear boundary handling |
| Precomputed coords buffer | Slower | Extra global mem read > integer div savings |
| Reciprocal division | No change | Compiler already optimizes |
| 2D NDRange + vload4 | Slower | 2D dispatch overhead still applies |
| read_imagef | Broken | Adreno 663 driver issue |
| reqd_work_group_size | No change | Driver ignores hint |
| NULL local_work_size | Mixed | Driver auto-tunes suboptimally |

## Build & Run

```bash
cd build
cmake ../host -DCMAKE_BUILD_TYPE=Release
make -j$(nproc)

# Quick test (2 resolutions)
./benchmark --quick

# Standard benchmark (4 resolutions)
./benchmark --stride

# Full benchmark
./benchmark --full

# Save results to file
./benchmark --stride --output results.log
```

## File Structure

- `solution/kernel.cl` -- Best optimized kernel
- `solution/baseline.cl` -- Original baseline kernel
- `solution/cpu_baseline.cpp` -- CPU reference implementation
- `host/benchmark.cpp` -- CPU vs GPU benchmark harness
- `host/CMakeLists.txt` -- Build configuration
- `experiments/summary.md` -- All 28 experiments
- `experiments/BEST.md` -- Best result pointer
- `kernel.toml` -- Kernel configuration
- `LESSONS.md` -- Optimization lessons learned
- `README.md` -- This file

## Experiment Count

28 experiments conducted. 4 key wins identified. 10+ dead ends documented.

## Conclusion

The kernel is **memory-bound** at ~48% peak bandwidth utilization. Further optimization requires fundamental algorithm changes (e.g., hardware texture filtering, which is broken on this Adreno driver).
