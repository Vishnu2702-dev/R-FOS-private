# ADR-0005 — Wait ordering: priority first, arrival sequence second

- Status: Accepted (2026-12-24)
- Related: `kernel/sync.c`, `kernel/signal.c`, `kernel/private.h`, `tests/integration/fairness.c`, requirements I03/I07

## Context
`best_waiter` in 0.1.0 scanned fixed task slots and only replaced the candidate on strictly higher priority (lower numeric value). Equal-priority waiters were therefore ordered by slot index, not arrival. A baseline fairness test reproduced a later waiter in a freed lower slot overtaking an earlier waiter for the first semaphore give. This violates FIFO fairness for equal urgency and can starve earlier waiters.

## Decision
- Give each blocked wait a monotonically increasing `wait_seq` from `k.wait_clock`.
- `best_waiter` chooses lowest numeric `effective` priority first; ties break on smallest `wait_seq` (arrival order).
- Apply the same check to semaphore `rf_give`, mutex handoff in `rf_unlock`, destroy busy test and inheritance recomputation (which inspects waiting tasks).
- Retain the single-held-mutex restriction for this increment; do not silently add multi-lock nesting without a deadlock/inheritance design.

## Consequences
- Equal-priority waiters are served FIFO regardless of task slot reuse; deterministic fairness test passes.
- Higher-priority waiters still pre-empt lower-priority waiters by design (fixed-priority scheduling); starvation of lower priorities remains an OPEN scheduling property (no deadline/priority-ceiling analysis).
- `wait_clock` is 64-bit and resets on kernel re-init along with the kernel state; `rf_id` uniqueness across re-init is preserved by the separate monotonic ID sequence.

## Alternatives rejected
- Pure FIFO across all priorities: breaks fixed-priority real-time semantics and priority inheritance tests.
- Round-robin among waiters: adds timing nondeterminism and does not fix priority ordering.
