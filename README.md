# auto-opencl-kernel

Autonomous OpenCL C kernel optimization framework for Qualcomm Adreno embedded GPUs.

The framework is designed for one goal: take a specified OpenCL kernel or kernel pipeline, run controlled experiments on the IQ9 device, and converge toward the best deployable kernel while preserving correctness and experiment traceability.

## Current Target Platform

```text
Device:    IQ9 / Qualcomm QCS9075
GPU:       Adreno 663
Runtime:   OpenCL 3.0
Workspace: /mnt/workspace/auto-opencl-kernel
```

## What This Repo Is

This repository is a **framework template**. Main branch should stay kernel-agnostic.

Each actual optimization campaign should live in its own branch:

```text
main
├── template/                  # reusable campaign skeleton
├── .claude/                   # commands and agent definitions
└── LESSONS.md                 # reusable Adreno/OpenCL lessons

branch: image-preprocess
├── kernel.toml
├── solution/kernel.cl
├── host/benchmark.cpp
└── experiments/
```

## Fast Start For A New Kernel

1. Create a branch.

```bash
git checkout main
git checkout -b <kernel-name>
```

2. Copy the template into branch root.

```bash
cp -r template/* .
```

3. Define `kernel.toml`.

`kernel.toml` is the benchmark contract. It must describe function names, argument order, buffer sizes, scalar values, NDRange dimensions, problem sizes, and correctness mode.

4. Put the target kernel in:

```text
solution/kernel.cl
```

5. If using CPU correctness, implement:

```text
solution/cpu_baseline.cpp
```

6. Build and test on IQ9:

```bash
mkdir -p build
cd build
cmake ../host -DCMAKE_BUILD_TYPE=Release
make -j$(nproc)
./benchmark --quick
```

7. Start autonomous optimization:

```text
/optimize
```

## Minimal `kernel.toml`

```toml
[kernel]
name = "hello_kernel"
description = "output[i] = input[i] * 2"

[[kernels]]
function = "hello_kernel"
ndim = 1
global_size = "N"
local_work_size = 0

[[kernels.args]]
name = "input"
type = "buffer_read"
size = "N * 4"

[[kernels.args]]
name = "output"
type = "buffer_write"
size = "N * 4"

[[kernels.args]]
name = "N"
type = "int"
source = "problem_size"

[problem_sizes]
quick  = [{N = 1024}, {N = 65536}]
stride = [{N = 1024}, {N = 16384}, {N = 65536}, {N = 1048576}]
full   = [{N = 1024}, {N = 4096}, {N = 16384}, {N = 65536}, {N = 262144}, {N = 1048576}]

[correctness]
enabled = true
mode = "cpu_baseline"
tolerance = 0.001
```

## File Ownership During Optimization

During a kernel experiment, the optimizer may edit only:

```text
solution/kernel.cl
```

Frozen infrastructure:

```text
host/benchmark.cpp
host/CMakeLists.txt
.claude/
scripts/
kernel.toml
```

If any frozen file changes, that is not a kernel experiment. It is a framework calibration and previous benchmark results are not directly comparable until the baseline is rerun.

## Agent Workflow

```text
Planner Agent
  -> writes one experiment plan

Optimizer
  -> edits solution/kernel.cl only
  -> runs quick and stride benchmark
  -> logs experiment

Decision Agent
  -> accepts, rolls back, requests A/B, explores, or stops

Profiler Agent
  -> used only when the bottleneck is unclear

Research Agent
  -> used for plateau or repeated failures
```

All agents communicate through files under `experiments/`. The optimizer should not pass long conversational summaries to agents.

## Benchmark Levels

| Level | Use | Rule |
|---|---|---|
| quick | compile and correctness smoke | must include small and large representative cases |
| stride | default iteration metric | used for accept/rollback decisions |
| full | new best and convergence check | required before final convergence |

Every benchmark should record:

```text
kernel_ms
total_ms
stdev_ms
correctness status
temperature before/after
```

## Production Readiness Checklist

Before trusting a branch result:

- `kernel.toml` matches the actual kernel signature.
- `host/benchmark.cpp` reads `kernel.toml`; no kernel-specific constants are hardcoded in the harness.
- `solution/kernel.cl` is the only file changed by kernel experiments.
- quick, stride, and full benchmarks pass correctness.
- `experiments/summary.md` contains every failed and successful experiment.
- `experiments/BEST.md` points to a real experiment snapshot.
- A/B was used for sub-5% differences.
- Any benchmark harness change caused a baseline rerun.

## Known Adreno 663 Lessons

- Avoid `image2d_t/read_imagef` unless revalidated on a newer driver.
- Do not assume vector types map to SIMD.
- Prefer enough NDRange parallelism over over-complex per-work-item code.
- Keep local memory small and measured.
- Treat transfer event timing cautiously; wall time matters for production.

## Commands

```bash
# Build in a kernel branch
mkdir -p build && cd build
cmake ../host -DCMAKE_BUILD_TYPE=Release
make -j$(nproc)

# Benchmark
./benchmark --quick
./benchmark --stride 2
./benchmark --full
./benchmark --quick --output /tmp/bench.log
```

Claude commands:

```text
/optimize
/benchmark --quick
/benchmark --stride 2
/benchmark --full
/log-experiment
```
