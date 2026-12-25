# Foundation Comparison and Selection — Audit A vs Archive B

Audit IDs: `AUD-REVE-001`, `AUD-RFOS-001` · Decision date: 2026-12-24 · Decision: **select Archive B (R-FOS 0.1.0-host) as foundation, build `R-FOS 0.2.0-host` programme independently; migrate no REVE-OS code**.

## 1. Method

Both archives were independently inspected across five passes (architecture, source, real-time/processor, aerospace reliability, independent verification) and probed on the same macOS arm64 host (AppleClang 21, CMake 4.5.2, Ninja 1.13.2, Python 3.9.6). Scores are engineering judgements (1 = weak/absent, 5 = strong within evidence available) intended to structure a decision, not a certification or mathematically exact rating. Evidence and defects are in the two audit reports and `registers/defects.csv`.

## 2. Criteria comparison

| # | Criterion | REVE-OS (Archive A) | R-FOS 0.1.0-host (Archive B) | Evidence / rationale |
|---|---|---|---:|---|
| 1 | Correctness | 2 | 4 | A: reproduced tick wrap, finite timeout→forever, timer tick re-entrancy, reset handle alias, unsafe free path. B: core passes original tests; reproduced waiter-order and pool-guard defects were bounded and are fixed in 0.2.0. |
| 2 | Architecture | 2 | 4 | A: broad research platform, cooperative step model, host-only; large surface dilutes kernel focus. B: compact layered kernel/API, explicit capacities/ownership, clear HOST vs OPEN allocation; missing target/mission layers are honestly marked. |
| 3 | Determinism | 2 | 4 | A: virtual ticks but host wall-clock in dispatch and re-entrant callbacks break time invariants. B: logical 64-bit ticks with overflow rejection, late periodic phase preservation, deterministic injected ticks/yields; fixed arrival-order waits. |
| 4 | Portability | 1 | 1 (baseline) → 3 (0.2.0 host) | A fails clean build on macOS (`_SC_NPROCESSORS_ONLN`, `ru_maxrss`), ARM/RISC-V are NULL stubs. B baseline is Windows-fiber/CMake-locked (AppleClang rejected); our POSIX adapter + portable CMake/campaign verified on macOS, Windows target and SPARC not executed. |
| 5 | Maintainability | 3 | 4 | A: modular and documented but multi-language (C/C++/Python/React/Rust), 826 tracked build files, missing raw results. B: ~1k lines kernel/HAL, warning-clean under strict flags, focused docs/requirements; upstream docs verbose but coherent. |
| 6 | Hardware compatibility | 1 | 1 | Neither has a working target BSP, physical drivers, interrupts, cache/DMA/ECC or board link. B provides a clearer GR740 candidate contract/linker fragment; A provides HAL table with ARM/RISC-V placeholders. Both are host-only. |
| 7 | Fault tolerance | 2 | 3 (baseline) → 4 (0.2.0 host) | A: event/fault-management demo, no containment, untrusted time state. B: FDIR monitor, bounded fault log, owner-exit detection, fault injection, now head/tail/overrun pool guards and correct waiter fairness; still no HW watchdog, persistence, MPU/ECC, trusted boot. |
| 8 | Testability | 3 | 4 | A: 8 CTest + Python/frontend/browser claims, but environment broad and hard to reproduce; host shims needed here. B: 13–16 compact deterministic tests, fault-injection build hook, tick injection; POSIX tooling now one-command reproducible. |
| 9 | Verification quality | 2 | 3 (baseline) → 4 (0.2.0 host) | A: report claims raw `results/` absent, Rust never compiled, LeakSanitizer/multi-OS unverified, dirty build artefacts. B: machine-readable evidence, trace checks, honest known issues; Windows-only evidence not reproduced by us, so we regenerated POSIX host evidence and explicitly deny target claims. |
| 10 | Dependency quality | 2 | 5 | A: C/C++/Python/React/Rust/Node stack; advisory audit unavailable, Rust uncompiled, broader supply chain. B: kernel has zero third-party runtime dependencies; host needs libc/pthreads; build needs CMake/Ninja/Python only (SPARC assembler built optionally for syntax check). |
| **Total (baseline archives)** | **20 / 50** | **33 / 50** | B leads despite shared hardware-port gap. |
| **Programme 0.2.0-host (this package)** | **not advanced** | **37 / 50** | Host portability, fault tolerance and host verification improved with reproduction; target capability still 1 and all target requirements OPEN. |

## 3. Decision rationale

1. **Accepted foundation:** R-FOS kernel/API, POSIX host adapter authored in this programme, tests, requirements register, documentation structure.
2. **Not accepted from Archive A:** any kernel/HAL/flight code, Rust validator, C++/Python/React ground stack or test claims. It remains an external reference only for comparison/regression; no files migrated.
3. **Reproduced defects addressed in 0.2.0-host:** RFB-02 waiter ordering and RFB-03 pool guard coverage fixed and host-verified; RFB-04 missed-counter saturation implemented and inspection-verified with a boundary-test gap open; host portability added for RFB-01/RFB-08 (POSIX host only).
4. **Open architecture blockers:** no pre-emptive target port, no approved GR740 board/BSP, no persistent storage, no hardware interrupts/timers/watchdog, no memory protection/ECC, no boot trust/update/authentication, no redundancy arbitration, no mission functions or qualification. No flight-readiness claim is made.

## 4. What would change the decision

A future re-evaluation should re-open this comparison if REVE-OS supplies a pre-emptive verified target port, fixes its reproduced time/tick/handle/heap defects, and provides complete raw evidence. None of those exist in the supplied archive.

## 5. Limitations

- Host-only evidence; no target execution for either archive.
- Independent verification in this report means first-party engineering audit with reproduced host probes, not accredited third-party assessment.
- Baseline R-FOS Windows evidence was not re-executed; only POSIX host results in `build/verify/verification.json` are claimed for 0.2.0-host.
