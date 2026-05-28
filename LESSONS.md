# LESSONS.md — resize_bilinear_normalized Optimization Log

## Effective Optimizations
- [Exp 8] 1D NDRange: **36% faster** (0.836→0.532ms). 2D grid dispatch has hidden overhead on Adreno 663.
- [Exp 11] __restrict + #pragma unroll: **2.6% faster** (0.532→0.518ms).
- [Exp 13] uchar4 vload4 vectorized loads: **39% faster** (0.518→0.314ms). Biggest single win.
- [Exp 14] vload4 + vstore3 vectorized I/O: **15% faster** (0.314→0.268ms).

## Ineffective Optimizations
- floor() removal: No change (compiler already optimizes)
- Multiple pixels/work-item: Always slower (register pressure, 4 attempts)
- Manual channel unroll: Slower than #pragma unroll
- half precision: Fails correctness or no change (3 attempts)
- __constant memory: No benefit for small param sets (2 attempts)
- NULL local_work_size: Mixed — faster for small, slower for large
- clamp vs min/max: Correctness FAIL on upscaling edge cases
- reqd_work_group_size: No change
- Reciprocal division: No change (compiler already optimizes)
- Precomputed coordinates: Slower (extra global memory read > integer division cost)
- 2D NDRange + vload4: Still slower than 1D

## Key Findings
1. **1D NDRange > 2D NDRange** on Adreno 663 (36% faster)
2. **vload4/vstore3 vectorized I/O is the biggest win** (54% combined)
3. **__constant memory has no benefit** for small param sets
4. **half precision fails correctness** for this workload
5. **Multiple pixels/work-item always hurts** on Adreno (register pressure)
6. **Don't use clamp(x, 0, width-2)** — boundary handling differs from max/min
7. **Precomputed coordinates are slower** — extra memory read > integer division savings
8. **The kernel is memory-bound** — further speedups need fundamental algorithm changes

## Final Best: 0.267ms (1920x1080→448x448), 0.122ms (320x240→448x448)
## Total speedup: 3.1x (0.836ms → 0.267ms)
