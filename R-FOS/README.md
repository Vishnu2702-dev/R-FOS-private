# R-FOS — Rêve Flight Operating System programme repository

**Version:** `0.2.0-host` (controlled host-simulation baseline) plus `dev-leon3-qemu` development boot increment
**Mission context:** TN-Scan-1 Earth-observation study, Rêve Spatial Aerospace
**Status:** host-simulation baseline verified on macOS arm64; LEON3/QEMU development boot image verified **in QEMU `leon3_generic` only**; **not GR740/LEON4 hardware verified, not pre-emptive, not flight ready, no spacecraft image**

This repository is the independent Rêve Spatial Aerospace engineering programme created after auditing both supplied archives. The Programme selected the R-FOS kernel/API from `Reve Chat GPT.zip` as the foundation and rewrote the evidence, requirements and assurance records around what can actually be reproduced. No code from `REVE-OS Claude.zip` was migrated. The original archives remain unchanged outside this repository.

Read the [Flight Readiness Assessment](docs/Flight-Readiness-Assessment.md) before making any use of this tree. The controlling rule is simple: **a host simulation test closes only a host requirement, never a target or flight requirement**. The register `requirements/Trace.csv` is normative.

## Verified in this increment

Executed on macOS 27.2.1 arm64 (Apple Silicon), AppleClang 21.0.0, CMake 4.5.2, Ninja 1.13.2, Python 3.9.6:

| Check | Result | Evidence |
|---|---|---|
| Portable host build and CTest, Debug | 16/16 passed | [verification.json](releases/evidence/2026-12-24-host-macos-arm64/verification.json) |
| Portable host build and CTest, Release | 16/16 passed | same JSON, plus `Release-results.xml` |
| Instrumented build (`-O1 -fsanitize=address,undefined`), CTest | 16/16 passed | same JSON, plus `Sanitized-results.xml` |
| Clang Static Analyzer over host translation units | 24 TUs, no diagnostics | same JSON (`static_analysis`) |
| Trace validation | 20 HOST requirements mapped to executed CTest names; 38 OPEN | same JSON; [Trace.csv](requirements/Trace.csv) |
| Synthetic HIL parser tests | 2/2 passed | same JSON; [test_screen.py](tests/hil/test_screen.py) |
| Draft SPARC reset/trap assembly syntax | GNU as 2.43 produced SPARC ELF32 relocatable objects | [assembly.txt](releases/evidence/2026-12-24-host-macos-arm64/gr740/assembly.txt) — **assembly syntax only** |
| Defect reproductions | REVE-OS defects REV-002/003/004; baseline R-FOS defects RF-002/RF-003 | [audit logs](releases/evidence/2026-12-24-host-macos-arm64/audit) |

### LEON3/QEMU development boot increment (emulator scope only)

Executed on the same macOS arm64 host with locally built GNU GCC 14.2.0 `sparc-elf` / binutils 2.43 and QEMU 11.2.0 (`leon3_generic`):

| Check | Result | Evidence |
|---|---|---|
| Reproducible freestanding SPARC V8 build | Clean builds in two directories produced byte-identical ELF and BIN | [build.txt](releases/evidence/2026-12-24-leon3-qemu/build.txt); ELF SHA-256 `777de56a…`; BIN SHA-256 `e5c6d2f7…` |
| Boot self-test in QEMU `leon3_generic` | **12/12 phases passed** (trap/timer/ICC, emulated timer -> cooperative sleep wake, dispatch, notifications, semaphores, inheritance/FDIR, fairness, timers boundary, FDIR, pool, queue/storage/logical-IRQ, 32-task stress) | [boot-serial.txt](releases/evidence/2026-12-24-leon3-qemu/boot-serial.txt); [target_verification.json](releases/evidence/2026-12-24-leon3-qemu/target_verification.json) |
| Repeatability | Canonical + 10 repeat runs exit 0; functional transcript identical after masking uncalibrated timer counts; raw final timer IRQ count observed 16 (canonical + 9 repeats) or 17 (1 repeat) | [qemu-repeatability.txt](releases/evidence/2026-12-24-leon3-qemu/qemu-repeatability.txt) |
| ELF layout and symbols | ELF32 MSB SPARC EXEC, entry `0x40000000`; `.text` `0x40000000`, `.trap_table` `0x4000a000`, `.bss` 313,776 B; 32 × 8 KiB static task stacks, 16 KiB scheduler stack, 8 KiB IRQ stack | [elf-info.txt](releases/evidence/2026-12-24-leon3-qemu/elf-info.txt), [map](releases/evidence/2026-12-24-leon3-qemu/rfos-leon3.map) |
| Development boot package | Scope-honest boot package with ELF, raw BIN, runner instructions and checksums | [releases/boot/leon3-qemu/](releases/boot/leon3-qemu/); `releases/rfos-leon3-qemu-dev-boot-2026-12-24.zip` |

This is a **cooperative flat-register development demonstrator on QEMU's `leon3_generic` model**, not a GR740/LEON4 port: no pre-emption, register-window spill/fill, FPU, nested IRQ, MMU/MPU, ECC/DMA, calibrated timing, persistence, secure boot or mission functions. The supplementary emulator trace is [Trace-QEMU.csv](requirements/Trace-QEMU.csv); the normative [Trace.csv](requirements/Trace.csv) remains **20 HOST / 38 OPEN** and none of K10–K13, J02–J03, H04 or B01 is closed.

Not verified and explicitly outside these increments: Windows host port, **GR740/LEON4 target/hardware** compile/link/boot, actual GR740 silicon or board behaviour, pre-emptive scheduling, calibrated timing/WCET, persistent storage, power-loss recovery, secure boot, authentication, HIL, independent review and flight qualification. See [Ports-and-BSP.md](docs/Ports-and-BSP.md), [Known Issues](docs/Known-Issues.md) and the [Flight Readiness Assessment](docs/Flight-Readiness-Assessment.md).

## Reproduce the host verification

From this directory (`R-FOS/`):

```sh
python3 -B tools/verify.py --out build/verify
```

The driver reconfigures fresh Debug, Release and ASan/UBSan build directories, runs all CTest cases with JUnit output, checks trace ownership/test links, runs the synthetic HIL parser tests, runs the Clang Static Analyzer over the generated compilation database and writes `build/verify/verification.json`. It exits non-zero on any failure, duplicate test, trace mismatch or source change during the run. The controlled copy of that file and its raw JUnit outputs are in `releases/evidence/2026-12-24-host-macos-arm64/`. The exact commands and environment are in [docs/Verification.md](docs/Verification.md) and [docs/Manual.md](docs/Manual.md).

## Reproduce the LEON3/QEMU development boot

From this directory (`R-FOS/`), with the local `sparc-elf` toolchain and `qemu-system-sparc` available:

```sh
ports/leon3/build.sh
python3 -B ports/leon3/run-qemu.py --elf build/leon3/rfos-leon3.elf --log build/leon3/boot-serial.txt
# full controlled capture: canonical boot + 10 repeat runs + evidence bundle
python3 -B ports/leon3/capture_evidence.py --runs 10
```

Expected: 12 phase lines ending in `PASS`, then `BOOT SELFTEST PASS (LEON3/QEMU development scope only)` and `final_timer_irqs=<N> swi=1 unexpected=0`. The emulated GPTimer counts vary with host/QEMU scheduling. Toolchain discovery, flags, memory map and scope limits are documented in [ports/leon3/README.md](ports/leon3/README.md) and [docs/Ports-and-BSP.md](docs/Ports-and-BSP.md).

## What changed from the selected baseline (0.1.0-host → 0.2.0-host)

- Added `ports/host/posix.c`, a deterministic single-active-task POSIX host adapter; retained the Windows fiber adapter as an unverified port. CMake accepts AppleClang/Clang/GCC on Windows/POSIX, and the campaign was ported from Win32 performance counters to `CLOCK_MONOTONIC` for host simulation.
- Fixed equal-effective-priority waiter selection to use arrival order (`wait_seq`) after effective priority; added the `fairness` regression that fails on the baseline and passes now (RF-002).
- Reworked the fixed pool guards: leading/trailing canaries, stored requested length, poisoned unused tail, quarantine on corruption; added `rf_damage_head` test hook and overrun tests (RF-003). These remain software diagnostics, not memory protection.
- Saturated the periodic overrun counter on overflow (RF-004; implemented and inspection-verified, dedicated boundary test remains an open test gap).
- Replaced the Windows-only verification driver with portable `tools/verify.py`; added programme registers, ADRs, audit reports and this documentation set.
- Added clearly marked **UNVERIFIED DRAFT** `ports/gr740/startup.S` and `trap_table.S`; assembled for syntax only with a locally built GNU binutils 2.43 `sparc-elf` assembler. No GR740 target image exists.

## LEON3/QEMU development boot increment (after 0.2.0-host)

- Added a separate emulator-scoped freestanding SPARC V8 development port in `ports/leon3/`: QEMU `leon3_generic` linker layout, flat-register (`-mflat`) cooperative context switch, static scheduler/IRQ/trap stacks and 32 × 8 KiB task stacks, trap table and ICC-preserving trap return, emulated GPTimer0 IRQ6 handling, polled UART, and a 12-phase boot self-test.
- Added reproducible `build.sh`, `run-qemu.py` and `capture_evidence.py`; controlled evidence in `releases/evidence/2026-12-24-leon3-qemu/`, controlled artifacts in `releases/boot/leon3-qemu/`, and development boot package `releases/rfos-leon3-qemu-dev-boot-2026-12-24.zip`.
- Recorded decision ADR-0008 and supplementary trace `requirements/Trace-QEMU.csv`. Normative host trace and all host evidence/fingerprint inputs remain unchanged; target requirements K10–K13, J02–J03, H04 and B01 stay OPEN. A selftest-support issue (RF-010, timer-count accounting when delayed across multiple emulated ticks) was fixed and verified (self-test helper only, not kernel).

## Repository map

| Path | Contents |
|---|---|
| `include/` | Public C11 declarations: kernel, IPC, pool, host HAL |
| `kernel/` | Task table, scheduler, logical time, sync/mutex, queue, notifications, private state |
| `memory/` | Fixed 64 × 128-byte guarded pool |
| `fdir/` | Fault latch, fault record ring, monitor checks |
| `hal/` | Simulated host HAL only (volatile store, software IRQs) |
| `ports/host/` | POSIX adapter (host-verified) and Windows fiber adapter (not executed) |
| `ports/leon3/` | **QEMU `leon3_generic` development boot port** (cooperative, emulator only; 12-phase self-test, scripts, README) — not GR740/hardware |
| `ports/gr740/` | GR740 candidate linker contract and draft assembly only — unverified, not linked, not executable |
| `simulation/` | POSIX host campaign and withheld-interrupt scenario |
| `tests/` | Unit, integration, stress, fault-injection C tests and synthetic HIL parser tests |
| `configs/` | Core source list and object-only cross-compile entry points |
| `requirements/` | SRS and normative traceability matrix (`Trace.csv`); supplementary emulator trace `Trace-QEMU.csv` |
| `docs/` | 22 programme documents, ADRs 0001–0008, audits, plans and Flight Readiness Assessment |
| `registers/` | Defects, risks, hardware/software dependencies, migration, changes, evidence, baseline |
| `releases/` | Host evidence bundle and QEMU dev evidence bundle, boot artifacts/package, SBOM, history, configuration baseline and checksum manifest |
| `bootloader/`, `security/`, `flight/*`, `pdhu/`, `drivers/` | Requirement-owned placeholders; README only, no implemented target code |
| `tools/` | Verification and static-analysis drivers |

## Documentation (1–22) and assessment

The index with file links is [docs/README.md](docs/README.md). The 22 required documents cover the two archive audits, comparison, SRS, traceability, architecture, kernel/API, interfaces, FDIR, boot/security, GR740 port plan, mission FSW, payload/PDHU, redundancy, verification plan/report, HIL procedures, manual, assurance, known issues, configuration management and programme plan. The separate [Flight Readiness Assessment](docs/Flight-Readiness-Assessment.md) records the current **NOT FLIGHT READY** verdict and exit gates. The increment closure summary is [docs/Increment-Report.md](docs/Increment-Report.md).

## Integrity and final-deliverable policy

Both original archives are preserved untouched with recorded SHA-256 digests in the audit reports and [provenance log](releases/evidence/2026-12-24-host-macos-arm64/audit/provenance.txt). The evidence file records normalized source hashes, tool versions, UTC timestamps, per-test outputs and trace links.

The named final packages (`R-FOS-COMPLETE.zip`, `R-FOS-HOST.zip`, `R-FOS-LEON4.zip`, `R-FOS-BOOT-LEON4.zip`, `R-FOS-KERNEL.zip`) and certification-style PDF/XLSX reports are intentionally **not** produced at this milestone: GR740 target, hardware HIL, boot/update security, mission-function and independent-assurance requirements are OPEN. The QEMU development boot package (`releases/rfos-leon3-qemu-dev-boot-2026-12-24.zip`) is explicitly scoped to the LEON3/QEMU emulator demonstrator and is not a substitute for any reserved final deliverable. Producing final packages now would misrepresent a host-verified baseline plus an emulator development boot demonstrator as a flight product.
