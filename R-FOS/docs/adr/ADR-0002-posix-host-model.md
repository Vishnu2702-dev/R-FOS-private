# ADR-0002 — POSIX host execution model for deterministic simulation

- Status: Accepted for host simulation only (2026-12-24)
- Related: `ports/host/posix.c`, `docs/Kernel-and-API.md`, `requirements/Trace.csv` K05/K10

## Context
R-FOS 0.1.0-host uses Windows fibers to give each simulated task a saved context and resume it at injected tick/yield points. The engineering host is macOS arm64 (AppleClang 21, POSIX). Kernel tests require switching between resumable tasks while preserving task locals and a single active execution owner.

## Decision
Implement `ports/host/posix.c` with one POSIX thread per task and a single global mutex/condition-variable handshake so **only one task thread or the dispatcher runs at a time**. Each occupied slot gets its OS task thread when the task is created; tasks park at `port_leave`, resume via `port_enter`, and are joined at deletion/shutdown. The kernel still owns time, state transitions, scheduling and all accounting.

## Consequences
- Preserves task-local stack/registers and lets the deterministic tick/yield scheduler run unmodified on macOS/Linux.
- A task that never calls a kernel park point still cannot be pre-empted; POSIX threads must not be mistaken for target pre-emption.
- Each simulated task consumes an OS thread stack (1 MiB requested); this is a host test resource, not a spacecraft stack allocation.
- Windows fiber port remains in tree but is unverified on this host. No SPARC/LEON4 context switch is claimed.

## Alternatives rejected
- `ucontext`/`makecontext`: deprecated/less portable on modern macOS and harder to reason about sanitizers.
- Single OS thread with explicit state machines: would require rewriting task code/tests and loses arbitrary resumable-call simulation.
- Claiming POSIX threads are target threads: rejected; would obscure portability and determinism limits.
