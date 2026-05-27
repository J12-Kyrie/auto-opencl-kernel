# CLAUDE.md — Branch Configuration

## Kernel Identity
- **Name**: [REPLACE_WITH_KERNEL_NAME]
- **Description**: [REPLACE_WITH_KERNEL_DESCRIPTION]
- **Branch**: [REPLACE_WITH_BRANCH_NAME]

## Kernel I/O Specification
[REPLACE: Input/output types, shapes, dimensionality]

## Numerical Traps
[REPLACE: Precision requirements, accumulator types, known pitfalls]

## Inherited Rules
All non-negotiable rules from Main/CLAUDE.md apply.
Agent architecture and dispatch rules from Main/.claude/ apply.
Benchmark infrastructure from Main/template/host/ applies.

## Branch LESSONS.md
This branch maintains its own LESSONS.md for kernel-specific experience.
PR only common GPU lessons back to Main/LESSONS.md after convergence.
