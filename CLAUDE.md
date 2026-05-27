# CLAUDE.md — auto-opencl-kernel Framework (Main Branch)

## Framework Identity
Production-grade autonomous OpenCL GPU kernel optimization framework for Qualcomm Adreno embedded GPUs. Kernel-agnostic — each kernel optimization campaign lives in its own branch.

- **Platform**: Qualcomm Adreno (tested: QCS9075 Adreno 663)
- **Language**: OpenCL C 3.0 with C++17 host
- **Repository**: https://github.com/J12-Kyrie/auto-opencl-kernel
- **Device**: ubuntu@192.168.100.102:/mnt/workspace/auto-opencl-kernel/

## Non-Negotiable Rules

### 1. Stay in OpenCL
Don't switch to GLSL, Vulkan Compute, or CPU NEON. Fix the kernel, don't flee the language.

### 2. Absolute Latencies Only
Report microseconds (us) and milliseconds (ms) from clGetEventProfilingInfo. Never speedup ratios.

### 3. One Optimization Per Iteration
Single variable change. A/B paired test for <5% differences.

### 4. No GPU Locally
All build/benchmark via SSH on target device. No local emulation.

### 5. Log Every Experiment
Including failures. Never skip /log-experiment. Never overwrite an existing result.md.

### 6. Never Stop the Loop
Only Decision Agent can issue STOP. max_iterations is a soft threshold.

### 7. No Benchmark Gaming
No pre-warmed queues, no buffer reuse tricks, no hiding transfer time.

### 8. anysearch Allowed for Research
Research Agent can use anysearch for OpenCL/Adreno documentation.

### 9. Full Autonomous Mode
ALL decisions go through Decision Agent (fresh spawn each time).
No user prompts. No interactive pauses. Optimizer executes, Agents decide.

## Kernel Configuration QA (Pre-requisite)

**Before running `/optimize` or any optimization loop, the kernel configuration MUST be fully defined through QA interaction with the user.**

This is a gate — the optimizer must NOT start until all items below are confirmed:

| Item | Example |
|------|---------|
| Kernel function name(s) | `resize_bilinear_normalized`, `transpose_to_patch` |
| Input/output buffer types and sizes | `uchar* src [h*stride]`, `float* dst [448*448*3]` |
| Scalar parameters and their semantics | `src_w`, `src_h`, `mean_r`, `grid_h` |
| NDRange dimensions | 2D `[dst_w, dst_h]` or 1D `[N]` |
| Problem sizes for quick/stride/full | `[{320,240}, {1920,1080}]` |
| Correctness check strategy | CPU baseline / gold-file / tolerance-only |
| Numerical traps | Accumulator precision, saturation bounds |
| Performance target or bottleneck hypothesis | Memory-bound? Compute-bound? Target latency? |

**QA Flow:**
1. User provides kernel.cl (or describes the operation)
2. Optimizer asks clarifying questions for any ambiguous items above
3. User confirms -> Optimizer writes `kernel.toml`
4. Only then: branch setup + `/optimize`

**Never assume** kernel semantics, buffer shapes, or correctness criteria. If the kernel.cl signature is ambiguous, ask. If the user says "optimize this kernel" without config details, start the QA — do not guess.

## Agent Quick Start

When a user says "optimize this kernel" or starts a new branch, follow this sequence:

```
1. QA PHASE (interactive — ask user, never assume)
   ├── Read kernel.cl to understand the operation
   ├── Ask: kernel function name(s)?
   ├── Ask: input/output buffer types and sizes?
   ├── Ask: scalar parameters and their semantics?
   ├── Ask: NDRange dimensions (1D or 2D)?
   ├── Ask: problem sizes for quick/stride/full?
   ├── Ask: correctness strategy (cpu_baseline / gold_file / none)?
   ├── Ask: numerical traps?
   └── Ask: performance target or bottleneck hypothesis?
   → Write kernel.toml with confirmed answers

2. SETUP PHASE
   ├── git checkout -b <kernel-name>
   ├── cp template/* to branch root
   ├── Write kernel.toml (from QA answers)
   ├── Write solution/kernel.cl (from user or template)
   └── Write solution/cpu_baseline.cpp (if cpu_baseline mode)

3. OPTIMIZE PHASE
   └── /optimize (fully autonomous — no more user interaction)
```

**Key rule**: QA phase is interactive. Setup and Optimize phases are autonomous.

## kernel.toml Schema Reference

Agents must know this schema to write correct kernel.toml files. Full reference:

```toml
[kernel]
name = "string"              # Display name
description = "string"       # One-line description

# One or more kernel functions (order = execution order for pipelines)
[[kernels]]
function = "string"          # Must match __kernel void name in kernel.cl
ndim = 1 | 2                 # NDRange dimensions
global_size = "expr"         # "N" for 1D, "[W, H]" for 2D
local_work_size = 0          # 0 = NULL (driver auto-tunes)

# Positional arguments (must match kernel signature order)
[[kernels.args]]
name = "string"              # For logging/readability
type = "string"              # buffer_read | buffer_write | buffer_rw | int | float
size = "expr"                # Buffer size in bytes (only for buffer types)
source = "string"            # "problem_size" or variable name (for int/float)
value = 123                  # Fixed literal (alternative to source)

# Problem sizes — each entry is a dict of variables available in size expressions
[problem_sizes]
quick  = [{N = 1024}, {N = 65536}]
stride = [{N = 1024}, {N = 16384}, {N = 65536}, {N = 1048576}]
full   = [{N = 1024}, {N = 4096}, {N = 16384}, {N = 65536},
          {N = 262144}, {N = 1048576}, {N = 4194304}, {N = 16777216}]

# Correctness verification
[correctness]
enabled = true | false
mode = "cpu_baseline" | "gold_file" | "none"
tolerance = 0.001            # Max absolute difference
```

**Expression language**: `N`, `W * H * 3 * 4`, `src_h * src_stride`. Variables come from problem_sizes dicts.

**Multi-kernel pipelines**: Define multiple `[[kernels]]` sections. Kernels execute in declaration order. Events chain automatically.

## QA Interaction Template

When the user provides a kernel.cl, ask these questions in order. Adapt wording to context — don't read this template verbatim:

```markdown
I need to configure the benchmark harness for your kernel. A few questions:

1. **Kernel function(s)**: I see `__kernel void X(...)` in your kernel.cl.
   Is this the only function, or is there a multi-stage pipeline?

2. **Buffer semantics**: For each buffer arg:
   - What data type? (uchar, float, int, etc.)
   - What's the size formula? (e.g., "width * height * 3 bytes")
   - Direction: input-only, output-only, or read-write?

3. **Scalar parameters**: For each non-buffer arg:
   - What does it represent?
   - Should it come from the problem_size, or is it a fixed constant?

4. **NDRange**: Is this a 1D kernel (one work-item per element) or 2D (one per pixel)?

5. **Problem sizes**: What input sizes should I test?
   - Quick (2 sizes): smallest and largest typical input
   - Stride (4 sizes): even spread across range
   - Full (8 sizes): comprehensive coverage

6. **Correctness**: How do we verify the output?
   - CPU baseline: I'll need a cpu_baseline.cpp
   - Gold file: pre-computed reference output
   - None: just check for NaN/Inf

7. **Numerical traps**: Any precision concerns? (bf16 overflow, saturation, etc.)

8. **Performance target**: What's the bottleneck hypothesis? (memory-bound? compute-bound?)
```

After user confirms all answers, write kernel.toml, then proceed to /optimize.

## Agent Architecture

```
Main Optimizer  ──spawn──▶ Planner Agent     (Step 2: picks optimization direction)
                ──spawn──▶ Profiler Agent     (on-demand: measures bottleneck)
                ──spawn──▶ Research Agent     (plateau trigger: diagnoses strategy)
                ──spawn──▶ Decision Agent     (every decision point: ACCEPT/ROLLBACK/EXPLORE/STOP)
```

All agents communicate via disk artifacts in `experiments/`. Each spawn creates a clean context window. See `.claude/commands/optimize.md` for dispatch rules.

## LESSONS.md — Two-Tier System

| Tier | Location | Scope |
|------|----------|-------|
| Common | `Main/LESSONS.md` | GPU optimization knowledge applicable across all kernels |
| Branch | `branch/LESSONS.md` | Kernel-specific experiments and findings |

When a branch completes, PR only merges common LESSONS entries back to Main.

## Branch Model

```
main                           ← Framework core (this branch)
├── template/                  ← Kernel project skeleton
│
├── branch: image-preprocess   ← Full project (inherits framework)
│   ├── solution/kernel.cl     ← resize+normalize+transpose
│   └── experiments/           ← 10 experiments
│
└── branch: <next-kernel>      ← Each kernel = one branch
```

Create new kernel branch: `bash scripts/create_branch.sh <kernel-name>`

## Repository Layout (Main Branch)

```
auto-opencl-kernel/
├── CLAUDE.md                   # ← THIS FILE (framework constitution)
├── LESSONS.md                  # Common GPU optimization knowledge
├── config.toml.example         # Device configuration template
├── .gitignore
├── .claude/
│   ├── settings.json
│   ├── commands/
│   │   ├── optimize.md         # /optimize loop with Agent dispatch
│   │   ├── benchmark.md        # /benchmark 3-level strategy
│   │   └── log-experiment.md   # Experiment logging
│   └── agents/
│       ├── planner.md          # Planner Agent definition
│       ├── profiler.md         # Profiler Agent definition
│       ├── research.md         # Research Agent definition
│       └── decision.md         # Decision Agent definition (★)
├── scripts/
│   ├── run_benchmark.sh        # SSH build + run + collect
│   ├── create_branch.sh        # Template → new kernel branch
│   └── pack_solution.py        # Archive for submission
└── template/                   # Kernel project skeleton
    ├── CLAUDE.md               # Branch-level config
    ├── LESSONS.md              # Branch-level experience log
    ├── solution/
    │   ├── kernel.cl           # Agent-editable (SINGLE FILE)
    │   └── baseline.cl         # CPU reference (read-only)
    ├── host/
    │   ├── benchmark.cpp       # Generic benchmark runner
    │   ├── CMakeLists.txt      # Build config
    │   └── opencl_accelerator.h # OpenCL boilerplate
    └── experiments/
        ├── BEST.md             # Golden reference for rollback
        ├── summary.md          # Experiment index
        └── .gitkeep
