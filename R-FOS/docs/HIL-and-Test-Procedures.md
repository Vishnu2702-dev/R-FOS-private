# HIL and Target Test Procedures

Document 17 · R-FOS 0.2.0-host + dev-leon3-qemu · Status: **procedures drafted; HIL NOT EXECUTED**. No board, probe, external time reference, harness or qualified lab setup exists in this programme. A separate QEMU `leon3_generic` development boot demonstrator exists for emulator scope only and is not HIL evidence.

## 1. Scope and safety prerequisites

This document defines the acceptance-level bench procedure for hardware-in-the-loop (HIL) verification of a future approved GR740/LEON4 target and TN-Scan-1 interfaces. It does not certify safety, prescribe flight operations or replace lab safety procedures. The current repository contains no GR740/target image; `ports/gr740/*.S` are draft assembly only. A separate LEON3/QEMU development boot image exists for QEMU `leon3_generic` emulator scope only and cannot be used as a target or HIL artifact.

Before any HIL run:

- Use authorized lab procedures, qualified test lead, isolated buses and inert load simulators; disconnect flight actuators and RF transmitters.
- Verify independent inhibits, power limits and emergency stop before energizing.
- Freeze board serial, revision, errata, schematics, BOM, harness, firmware image and test procedure revisions; record hashes in the run manifest.
- Obtain approved acceptance budgets, calibration reference and independent witness/sign-off.
- Do not infer CPU timing from host timestamps or software counters lacking calibration.

## 2. Current evidence status

| Item | State |
|---|---|
| HIL procedure text (this doc + `tests/hil/README.md`) | Drafted |
| Offline trace CSV parser `tests/hil/check_trace.py` | Source present |
| Parser synthetic tests `tests/hil/test_screen.py` | 2/2 passed (fixtures only) |
| Any actual board capture CSV | None |
| Any target image SHA-256 / calibration ID | None |
| LEON3/QEMU development boot evidence (emulator only) | 12/12 cooperative self-test phases passed in QEMU 11.2.0 `leon3_generic`, canonical + 10 repeat runs; not a board capture, not a target image, not timing/HIL evidence (ADR-0008) |
| Any HIL witness record | None |

## 3. Trace schema and parser screen

CSV header:

```text
board,image_sha256,calibration,run,metric,begin_ns,end_ns,uncertainty_ns,budget_ns
```

Rules enforced by `check_trace.py` (provided via `tests/hil/check_trace.py`, exercised synthetically):

- Every row complete (no missing/blank cells); one file contains one board, one SHA-256 image digest (64 hex chars), one calibration identity across rows.
- `metric` is one of `irq`, `dispatch`, `context`, `execution`, `response`.
- Counters are unsigned decimal integers; `budget_ns > 0`; `end_ns > begin_ns`; interval plus uncertainty must not exceed budget: `end - begin + uncertainty <= budget`.
- For each `run`, all five metrics must be present; parser returns peak `(end-begin+uncertainty)` per run/metric.
- A clean screen only rejects obvious malformed/over-budget data; it does **not** prove sample sufficiency, calibration correctness, hazard coverage, WCET bound or acceptance.

Example (synthetic, not a hardware result): rows for one run/board/image/calibration with all five metrics and exact/lower budgets pass `test_screen.py`.

## 4. Hardware/fixture acceptance procedure (from upstream bench plan, retained)

1. **Freeze configuration:** board serial, revision, errata, schematic, parts, harness revisions. Record CPU configuration, ABI, linker map, reset controller, oscillator, memory checks, boot straps, watchdog wiring and debug/trace access. Confirm executable identity, approved workload, safety limits and acceptance budgets.
2. **Calibrate time:** calibrate external time reference against trace port; record resolution, drift, trigger offset, wrap handling and uncertainty. Map hardware trace channels to source events (IRQ assertion, ISR entry, ready transition, dispatch, context save/restore, job entry/completion, release). Do not infer CPU timing from host timestamps.
3. **Measure five metrics:** record hardware interrupt assertion → first ISR instruction (`irq`), ready transition → dispatch (`dispatch`), final save → first restored instruction (`context`), job entry → completion (`execution`), release → completion (`response`). Collect synchronized raw counters under idle, saturated bus, cold/warm cache, memory scrub and co-runner/DMA interference; include arrivals during critical sections. Use the relative deadline as budget for response.
4. **Inject faults:** approved corrected/uncorrectable ECC errors, missed ticks/beats, invalid frames, interrupted updates, stale peer, conflicting grants, link loss, sensor failure, watchdog expiry. Verify actual inhibits, reset journal and recovery state before each restart. Stop on lost instrumentation, unexpected output or protection failure.
5. **Record evidence:** raw traces, calibration IDs, immutable image digest, test procedure revision, operator and witness signatures. Export metrics to CSV schema and run the parser rejection screen. Preserve all failed/invalid captures as well; never edit raw traces.

## 5. Planned HIL test matrix (ALL NOT EXECUTED)

| ID | Area | Stimulus / procedure | Acceptance evidence | Linked requirements |
|---|---|---|---|---|
| HIL-01 | Boot/reset | Cold/warm reset, power-cycle, watchdog reset; verify reset cause and log retention | Boot log, reset journal, witness | B01, F03 |
| HIL-02 | Trusted boot/update | Invalid signature/image/version; interrupted commit at every stage; recovery path; reset storm; anti-rollback | Negative tests, power-cut recovery, version ledger | B02–B03 |
| HIL-03 | Interrupts/traps | Physical timer/device IRQ, spurious/nested sources, invalid restore, mask/restore | Vector/trace check, fault response | J02–J03, K10 |
| HIL-04 | Context/scheduling | Window/FPU/trap stress, pre-emption latency, priority inversion, high load | Five metrics + response analysis, WCET inputs | K10–K13, K05 |
| HIL-05 | Memory/ECC | Corrected/uncorrectable ECC injection, stack guard, partition violation, DMA containment | Error report/isolation, guard high-water | M03–M04, K11 |
| HIL-06 | Persistence | Power loss at commit/erase/write; corrupted journal/metadata; interrupted storage | Last valid state or quarantine, no silent corruption | F03, B03, P03 |
| HIL-07 | Watchdog/FDIR | Stuck CPU/task, missed heartbeat, no unconditional kick; independent watchdog expiry and output inhibit readback | Watchdog trace, output inhibit measurement | F02, F01, K09 |
| HIL-08 | Command/security | Modified/stale/duplicate/out-of-window/role-denied frames; key rotation/revocation; reset replay | Denied actions, audit log, key handles | S01–S02, F10 |
| HIL-09 | Comms | Saturated downlink, link timeout, priority of command/housekeeping over payload, malformed frames | Latency/priority evidence, link policy behavior | F09–F10 |
| HIL-10 | ADCS/EPS/thermal | Stale/invalid sensors, controller loss, brownout/load shed, hot/cold/open heater sensor | Safe-mode/transition matrix, hardware cutout verification | F04–F08 |
| HIL-11 | Payload/PDHU | DMA upset, truncated transfer, compression integrity, interrupted commit, backlog/link loss, per-mode abort, saturation | Descriptor/credit traces, product integrity, OBC latency unaffected | F11, P01–P04 |
| HIL-12 | Redundancy | Simultaneous boot, split-brain, failed inhibit/readback, stale/mismatched checkpoint, epoch exhaustion, peer loss | Fencing/readback traces, recovery sequence | R01–R02 |
| HIL-13 | Long duration | Extended mission-representative load with fault campaign and coverage/soak | Duration/coverage report, witnesses | V03–V04 |
| HIL-14 | Independent rebuild | Rebuild from controlled source/toolchain, compare hashes, verify SBOM/trace/manifest | Independent rebuild/approval record | V05 |

## 6. Current blockers and next HIL milestone

Blockers: no approved GR740 board/schematics, no approved target C compiler/BSP/image, no approved GR740/LEON4 emulator or board, no calibrated trace/time reference, no bench safety authorization, no HIL injector hardware, no independent witness. A separate QEMU 11.2.0 `leon3_generic` development boot self-test exists under `ports/leon3/` (see [Ports-and-BSP.md](Ports-and-BSP.md) §2 and ADR-0008), but it is cooperative, flat-register, uncalibrated and emulator-model-specific; it does not satisfy any HIL row. Until target inputs are supplied, every HIL row above is **NOT EXECUTED**, and no timing, latency, availability, reliability, security or flight-readiness credit exists. The first executable HIL milestone is HIL-01/HIL-03/HIL-04 on an approved target once a loadable, instrumented development image exists; this requires completion of the port prerequisites in [Ports-and-BSP.md](Ports-and-BSP.md).
