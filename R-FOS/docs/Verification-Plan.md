# Verification and Validation Plan

Document 15 · R-FOS `0.2.0-host` + `dev-leon3-qemu` · Scope: host-simulation verification and QEMU `leon3_generic` development-boot verification executed as stated; GR740/LEON4 target and HIL plan OPEN.

## 1. Objectives and integrity rules

1. Every claimed implemented behaviour maps to an executable check (HOST) and a requirement ID; no simulation test closes a target/flight requirement (OPEN).
2. Verification runs must be reproducible from a pristine tree with recorded commands, environment, tool versions, UTC timestamps and normalized source hashes; evidence is machine-readable and reviewed.
3. Defects found in audits/baselines must have reproduction evidence; fixes require a regression that fails on the unfixed behaviour and passes on the fix (where technically possible).
4. Do not infer timing, hardware, security, reliability or qualification from host tests. Unavailable measurements are reported **NOT EXECUTED**.
5. A failing command, missing suite, trace mismatch, warning or source change during a verification run invalidates that evidence run.

## 2. Verification levels and methods

| Level / method | Scope in this increment | Status |
|---|---|---|
| Host unit tests | Kernel/API behaviours: lifecycle, scheduling, timers, notifications, sync, queues, storage bounds, pool guards, fault log | Executed: `lifecycle`, `timers`, `signals`, `channels`, `synchronization`, `storage`, `pool` |
| Host integration tests | Dispatch/priority rotation, inheritance/timeout, interrupts, fairness regression, boundary arithmetic, object lifetime | Executed: `dispatch`, `inheritance`, `interrupts`, `fairness`, `boundaries` |
| Host stress test | Capacity/rotation/queue/pool events and repeated reset/re-init | Executed: `stress` |
| Host fault-injection tests | Simulated stack/memory/exception reports, fault ring saturation, inhibition, teardown | Executed: `faults` |
| Host scenarios | Simulated interrupt/full background queue campaign; withheld-service heartbeat expiry | Executed: `campaign`, plus CTest case `loss` invoking `campaign --loss` |
| Static analysis | Clang Static Analyzer across compiled host TUs (24) | Executed; no diagnostics; not MISRA/full proof |
| Sanitizers / strict flags | Debug, Release, ASan+UBSan; `-Wall -Wextra -Wpedantic -Werror -Wconversion -Wshadow -Wstrict-prototypes` | Executed for host |
| Requirements trace check | ID uniqueness, valid owner dirs, valid states, every HOST row ↔ executed CTest (both directions) | Executed by `tools/verify.py` |
| Offline HIL parser tests | CSV parser acceptance/rejection fixtures | Executed synthetically (`test_screen.py`, 2 tests) |
| Draft assembly syntax check | GNU as 2.43 sparc-elf assemble `startup.S`/`trap_table.S` to ELF32 objects | Executed (assembly only; GR740 draft not linked/booted) |
| LEON3/QEMU development boot | Freestanding SPARC V8 build with local GCC 14.2.0/binutils 2.43; QEMU 11.2.0 `leon3_generic` boot + 12-phase cooperative self-test; canonical + 10 repeats; supplementary `Trace-QEMU.csv` | Executed — **QEMU `leon3_generic` development scope only** (ADR-0008); not GR740, not pre-emptive/timing/security/flight |
| GR740 target C compile / link / emulator boot | Approved SPARC C build, BSP link, approved emulator/board load/boot | **NOT EXECUTED** (no approved compiler/runtime/board/GR740 emulator; QEMU `leon3_generic` is not a GR740 model) |
| Target HIL timing/fault/security | IRQ/dispatch/context/execution/response traces, calibrated clock, fault injection, watchdog, boot/update/power-cut, fencing | **NOT EXECUTED** |
| Mission/security functions | Mode matrix, sensors, payload/PDHU, command crypto, key mgmt, redundancy arbitration | **NOT IMPLEMENTED/NOT EXECUTED** |
| Independent assessment | Accredited third-party review, standards compliance, qualification | **NOT EXECUTED/NO CLAIM** |

## 3. Host verification procedure (executed)

From `R-FOS/` on the recorded host:

```sh
python3 -B tools/verify.py --out build/verify
```

`tools/verify.py` performs:

1. Fingerprints all tracked inputs in `CMakeLists.txt`, `requirements/Trace.csv`, `include`, `kernel`, `memory`, `fdir`, `hal`, `ports/host`, `configs`, `tests`, `simulation`, `tools` (normalized LF, SHA-256) before and after the run; fails if changed.
2. For each configuration — Debug, Release, Sanitized (`-O1 -fsanitize=address,undefined -fno-omit-frame-pointer`) — configures fresh (`cmake --fresh`) with clang/Ninja, builds, runs `ctest --output-on-failure --output-junit`, parses JUnit, fails on any failure/error/skip/duplicate test name, checks trace links and that test sets are identical across configurations.
3. Runs `tests/hil/test_screen.py -v` with Python `-B`.
4. Runs `tools/analyze.py` (Clang Static Analyzer) over every compiled TU in the Debug compilation database, requiring no stderr/stdout diagnostics.
5. Records tool versions, platform, UTC start/end, HOST/OPEN requirement lists, per-test outputs, normalized hashes and an explicit `not_executed` list into `verification.json`.

The controlled run and raw JUnit XML are archived under `releases/evidence/2026-12-24-host-macos-arm64/`; see [Verification.md](Verification.md).

## 4. Regression and defect-closure rules

- New behaviour gets a requirement row/owner/test link; register tests in `tests/suites.cmake` so CTest/trace sees them.
- Fixes for reproduced defects require a regression demonstrating failure on the old behaviour (kept as audit evidence or baseline probe) and pass in all three host configurations.
- Test failures must be observable via non-zero exit/`CHECK`/`OK` macros (asserts are not relied on; builds keep checks enabled in Release because macros are explicit).
- A defect is `FIXED_VERIFIED` only after fix and regression pass in the current evidence run; source-inspection-only fixes must be marked `IMPLEMENTED / INSPECTION-VERIFIED` with residual test gap recorded (currently RF-004).
- No test may rely on wall-clock deadlines/timing thresholds for correctness; 30 s CTest timeout protects against hangs but is not a real-time requirement.
- Host test evidence is invalidated by source/test/trace changes until `tools/verify.py` is rerun and archived.

## 5. Target and HIL verification plan (OPEN)

When hardware/toolchain/mission inputs exist:

1. **Toolchain and static checks:** approved SPARC C compiler/linker, compile core with `RF_OBJECT_ONLY` and reviewed flags; warnings-as-errors; static analysis; link map/stack/trap-table placement check; deterministic build/rebuild hash.
2. **Approved GR740 emulator/ISS or board smoke:** reset entry, stack bounds, trap table, window spill/fill, timer IRQ, context switch save/restore, idle. No approved GR740/LEON4 emulator/board is installed/validated; QEMU `leon3_generic` is a separate LEON3 development demonstrator only (§5), not a GR740 model.
3. **Board bring-up tests:** clock/reset, UART/log, RAM/ECC, timer tick, IRQ controller, basic storage/NVRAM, watchdog.
4. **Target kernel tests:** pre-emption on physical IRQ, nested/spurious IRQ policy, window/FPU context stress, static stack guard/high-water, exception/trap invalid restore, memory partition violation, DMA containment, persistent journal interruption, watchdog expiry.
5. **HIL measurement campaign:** follow [HIL-and-Test-Procedures.md](HIL-and-Test-Procedures.md); calibrated external reference; record `irq`, `dispatch`, `context`, `execution`, `response` metrics with uncertainty and budget; include bus/DMA/cache interference and saturated conditions; analyze WCET/response bounds separately from observed maxima.
6. **Fault-injection campaign:** ECC corrected/uncorrectable, power loss at all commit points, reset storm, watchdog stuck CPU, bus saturation, split-brain/fencing, stale peer, link loss, sensor failures, payload abort.
7. **Independent verification:** independent team witnesses raw captures, reviews trace/coverage/hazards/deviations, rejects unsupported claims; standards tailoring and release approval per approved assurance plan.

No GR740 target/HIL test in this list has been executed. The HIL CSV schema and parser are defined, but parser tests use synthetic fixtures only. The separate LEON3/QEMU development boot in §5 does not satisfy any step in this list.

## 5. LEON3/QEMU development boot verification (executed, emulator only)

Scope: **QEMU `leon3_generic` (LEON3/SPARC V8 emulator) development boot only** per ADR-0008. It verifies a cooperative flat-register freestanding build/boot self-test on the emulator; it is not GR740/LEON4 target verification, pre-emption, calibrated timing, security or flight evidence.

Executed procedure from `R-FOS/`:

```sh
ports/leon3/build.sh
python3 -B ports/leon3/run-qemu.py --elf build/leon3/rfos-leon3.elf --log build/leon3/boot-serial.txt
python3 -B ports/leon3/capture_evidence.py --runs 10
```

`capture_evidence.py` performs:

1. Two clean builds in separate directories (`build/leon3`, `build/leon3-repro`) with strict warnings-as-errors freestanding flags (`-std=c11 -mcpu=v8 -mflat -msoft-float -O2 -g ... -Werror -Wconversion -Wshadow -Wstrict-prototypes -fdebug-prefix-map=<ROOT>=. -DRF_INJECTION`) and requires byte-identical ELF and BIN.
2. Copies controlled ELF/BIN to `releases/boot/leon3-qemu/`, captures `readelf`/size/symbol layout (`elf-info.txt`) and linker map (`rfos-leon3.map`).
3. Runs one canonical QEMU `leon3_generic` boot and ten repeat runs with `run-qemu.py`; validates the emulator-only scope banner, all 12 phase patterns, PASS marker, absence of failure/trap markers, timer accounting (`phase2 after - before >= 4`) and exit 0.
4. Writes canonical `boot-serial.txt`, repeatability summary `qemu-repeatability.txt` (normalizing `timer_irqs`/`final_timer_irqs` counts for functional comparison; raw counts expected to vary) and `target_verification.json` (schema `rfos-leon3-qemu-evidence-1`).

Expected result: 12/12 phases pass in canonical + 10 repeats; two clean builds byte-identical; normalized functional transcript unique = 1; raw transcripts may differ only in uncalibrated emulated GPTimer0 count; `target_verification.json` result PASS with explicit `not_verified` list. Any build mismatch, missing phase/PASS marker, failure marker, invalid timer accounting or repeat failure exits nonzero.

Evidence: `releases/evidence/2026-12-24-leon3-qemu/`; artifacts/package: `releases/boot/leon3-qemu/` and `releases/rfos-leon3-qemu-dev-boot-2026-12-24.zip`; supplementary trace `requirements/Trace-QEMU.csv` (QEMU-01..16). This evidence closes **no** row in normative `requirements/Trace.csv`.

## 6. Target and HIL verification plan (OPEN)

`requirements/Trace.csv` is updated whenever a requirement is added/changed or a test name changes. `tools/verify.py` enforces owner-directory existence, uniqueness, valid states and HOST↔CTest bijection for the normative host trace. OPEN rows are reviewed at each increment; closing an OPEN row requires the described target/HIL/analysis/review evidence, not a host simulation test or QEMU LEON3 development self-test. `requirements/Trace-QEMU.csv` is a separate supplementary emulator-development trace (QEMU-01..16); it does not alter the normative 58-row trace or tool validation. Review findings and changes are recorded in `registers/changes.csv`, `registers/defects.csv`, `registers/evidence.csv` and [Increment-Report.md](Increment-Report.md).
