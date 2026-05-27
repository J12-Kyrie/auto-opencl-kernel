# CLAUDE.md — auto-opencl-kernel

Production framework for autonomous OpenCL C kernel optimization on Qualcomm Adreno GPUs.

This repository is the **framework main branch**. A real optimization campaign must run in a kernel branch copied from `template/`.

## Mission

Optimize one specified OpenCL kernel or kernel pipeline through repeated:

```text
plan -> edit only solution/kernel.cl -> benchmark -> log -> decision -> repeat
```

The framework must avoid wasting context on rediscovering project rules. Read this file first, then use the branch `kernel.toml` as the source of truth.

## Hard Rules

1. **Stay in OpenCL C.** Do not switch to Vulkan, GLSL, CUDA, CPU NEON, or a different runtime.
2. **Kernel scope means one editable target:** `solution/kernel.cl`.
3. **Benchmark harness is frozen infrastructure:** do not edit `host/benchmark.cpp`, `host/CMakeLists.txt`, `.claude/`, or `scripts/` during a kernel experiment.
4. **One optimization per experiment.** Coupled edits make attribution invalid.
5. **Correctness gates performance.** A faster incorrect kernel is a failed experiment.
6. **Log every experiment.** Failures must have `result.md` and `bench.log`.
7. **Absolute timings only.** Use ms/us from benchmark logs; avoid speedup-only reporting.
8. **All decisions go through Decision Agent.** Optimizer executes decisions; it does not override them.
9. **No benchmark gaming.** Do not hide transfer costs, change problem sizes, warmups, or correctness checks to make a candidate look better.

## Required Branch Layout

```text
<kernel-branch>/
├── CLAUDE.md                 # branch notes, short
├── LESSONS.md                # branch-specific findings
├── kernel.toml               # required, benchmark contract
├── solution/
│   ├── kernel.cl             # only file optimized by kernel loop
│   ├── baseline.cl           # algorithm notes
│   └── cpu_baseline.cpp      # optional correctness reference
├── host/
│   ├── benchmark.cpp         # frozen harness, reads kernel.toml
│   └── CMakeLists.txt
└── experiments/
    ├── BEST.md
    ├── summary.md
    ├── decision_context.md
    ├── decision.md
    ├── profile.md
    └── exp_N/
        ├── plan.md
        ├── kernel.cl
        ├── bench.log
        └── result.md
```

## Kernel Contract

`kernel.toml` is mandatory and is the only benchmark contract. Do not infer kernel semantics from comments if `kernel.toml` disagrees.

It defines:

- kernel function names and execution order
- positional arguments
- buffer directions and byte-size expressions
- scalar sources or fixed values
- NDRange dimensions
- quick/stride/full problem sizes
- correctness mode and tolerance

If `kernel.toml` is missing or ambiguous, stop optimization and create a config-fix task.

## Preflight Before `/optimize`

Run these checks before any experiment:

```bash
test -f kernel.toml
test -f solution/kernel.cl
test -f host/benchmark.cpp
test -f host/CMakeLists.txt
git diff --name-only
```

For a kernel experiment, the only allowed dirty file before benchmark is:

```text
solution/kernel.cl
```

If any framework or harness file changed, Decision Agent must return:

```text
FRAMEWORK_DIRTY | SCOPE_VIOLATION | BENCHMARK_DRIFT
```

and the optimizer must not compare that result with previous kernel experiments.

## Autonomous Loop

```text
Step 0  Bootstrap baseline if experiments/summary.md is empty
Step 1  Assess branch state and preflight
Step 2  Planner Agent writes exp_N/plan.md
Step 3  Optimizer edits only solution/kernel.cl
Step 4  /benchmark quick
Step 5  /benchmark stride 2
Step 6  /log-experiment
Step 7  Decision Agent writes experiments/decision.md
Step 8  Execute decision and continue
```

Decision Agent actions:

```text
ACCEPT
ROLLBACK
AB_TEST
EXPLORE
SKIP
STOP
SCOPE_VIOLATION
BENCHMARK_DRIFT
FRAMEWORK_INVALID
```

## Agent Roles

| Agent | When | Output | Authority |
|---|---|---|---|
| Planner | every iteration | `experiments/exp_N/plan.md` | chooses one candidate edit |
| Profiler | on demand | `experiments/profile.md` | identifies measured bottleneck |
| Research | plateau/dead end | `experiments/exp_N/plan.md` or diagnosis | proposes strategy pivot |
| Decision | every decision point | `experiments/decision.md` | final accept/rollback/stop authority |

Agents communicate only through disk artifacts. Do not pass long subjective summaries in prompts; point agents to files.

## Benchmark Model

`host/benchmark.cpp` is framework infrastructure. It may be improved only in a framework calibration change, not during kernel optimization.

If benchmark harness changes:

1. mark old results as non-comparable,
2. rerun baseline as a new `exp_1` or calibration experiment,
3. update `BEST.md` only after full benchmark.

## Qualcomm Adreno Rules

Known from IQ9 / Adreno 663:

- `read_imagef` in kernels is unreliable on this device; treat `image2d_t` as a known dead end unless a new driver is proven.
- Manual `vload4` of uchar often gives no gain; compiler already coalesces simple loads.
- Explicit work-group tuning is often flat; prefer `local_work_size = 0` unless profiling proves otherwise.
- Adreno is scalar; vector types are syntax/convenience, not guaranteed SIMD.
- Keep local memory under ~4 KB per work-group unless occupancy impact is measured.
- Use event timing for kernel stages, but treat transfer timing cautiously; wall time matters for production.

## Main Branch Policy

Main branch contains:

```text
.claude/
template/
LESSONS.md
README.md
config.toml.example
```

Kernel-specific experiments, best kernels, and branch lessons stay on kernel branches. Merge back only framework fixes and truly reusable lessons.
