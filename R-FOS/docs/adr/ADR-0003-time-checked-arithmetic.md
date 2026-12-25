# ADR-0003 — Checked logical time and saturating overrun accounting

- Status: Accepted (2026-12-24)
- Related: `kernel/time.c`, `kernel/core.c`, `tests/unit/timers.c`, `tests/integration/boundaries.c`

## Context
R-FOS uses an unsigned 64-bit logical tick (`k.stats.now`) with explicit `rf_advance`/`rf_tick`. Existing code already rejects `delta` or `delay` overflow (`delta > UINT64_MAX - now`) and rejects timer arming past the end. An audit found the periodic `missed` counter could wrap silently when a late timer catches up by many periods (RFB-04). REVE-OS demonstrated how unchecked tick/deadline arithmetic can become a hang.

## Decision
- Keep logical 64-bit ticks as the only kernel time base; do not read host wall clock in kernel code.
- Reject overflow of `now + delta`, `now + delay`, `now + timeout`, `now + period`, `now + heartbeat` explicitly with `RF_RANGE`.
- Preserve late periodic phase (`due = now + period - (late % period)`) and count skipped periods.
- Saturate `missed` at `UINT64_MAX` on overflow. `increment()` continues to saturate other counters.

## Consequences
- Time behaviour is deterministic and unit-testable at boundary values; all wait/timer paths remain 64-bit bounded.
- No conversion between ticks and UTC/physical time is defined here; target calibration (K12) remains OPEN.
- A dedicated test exercising `missed` saturation near `UINT64_MAX` is still an OPEN test gap (see defects register RF-004 note).

## Alternatives rejected
- 128-bit time: not portable to all target ABIs/toolchains under review and unnecessary for current host model.
- Wrapping semantics: hides faults and breaks deadline integrity.
