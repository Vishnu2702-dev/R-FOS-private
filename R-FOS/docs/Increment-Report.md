# Increment Report — R-FOS 0.2.0-host + dev-leon3-qemu

Date: 2026-12-24 · Prepared by: Rêve Spatial Aerospace engineering programme (AI organisation) · Status: host-simulation baseline verified; **LEON3/QEMU development boot verified in QEMU `leon3_generic` only**; GR740/LEON4 target, HIL, mission, security and flight scope OPEN.

## Completed

- Preserved both supplied archives unchanged (SHA-256 captured in audit reports/provenance log); extracted working copies for audit only. Original archive digests still match after this increment.
- Independently audited both archives across five passes (architecture, source, real-time/processor, aerospace reliability, independent verification) with reproducible host probes and structured findings in `docs/audit/REVE-OS-Audit.md` (AUD-REVE-001, REV-001..008) and `docs/audit/R-FOS-Audit.md` (AUD-RFOS-001, RFB-01..09).
- Compared/scored both archives and recorded foundation selection (R-FOS kernel/API + programme-authored POSIX host adapter; no REVE-OS source migrated) in `docs/audit/Comparison.md` and ADR-0001.
- Built the controlled `R-FOS 0.2.0-host` repository: public API, host-verified kernel, memory pool, FDIR monitor, simulated HAL, POSIX host port, unverified Windows port retained, POSIX campaign, tests, configs, tools, requirements, ADRs, registers and documents 1–22 + Flight Readiness Assessment.
- Fixed baseline defect RF-002 (equal-effective-priority waiter ordering now arrival-order via `wait_seq`); added `fairness` regression that fails on baseline and passes on fixed build.
- Fixed baseline defect RF-003 (pool guard coverage: leading/trailing canaries, stored requested length, poisoned tail, quarantine); extended `pool` tests for head/tail/overrun/quarantine/exhaustion; added `rf_damage_head` test hook.
- Implemented RF-004 saturating periodic overrun counter (inspection-verified; boundary test gap tracked).
- Added portable `tools/verify.py` and retained/executed `tools/analyze.py`; created machine-readable host evidence JSON and raw JUnit XMLs archived in `releases/evidence/2026-12-24-host-macos-arm64/`.
- Added clearly marked UNVERIFIED DRAFT `ports/gr740/startup.S` and `trap_table.S`; assembled syntax-only with locally built GNU binutils 2.43 `sparc-elf` as; recorded object format/hashes/scope. Draft linker contract retained.
- Added separate emulator-scoped **LEON3/QEMU development boot port** under `ports/leon3/` (ADR-0008): freestanding SPARC V8 build, QEMU `leon3_generic` linker layout, flat-register (`-mflat`) cooperative context switch, static scheduler/IRQ/trap stacks and 32 × 8 KiB task stacks, trap table and ICC-preserving return, emulated GPTimer0 IRQ6 counting, polled UART, minimal runtime and a 12-phase boot self-test.
- Added reproducible `ports/leon3/build.sh`, `run-qemu.py` and `capture_evidence.py`; captured frozen QEMU development evidence in `releases/evidence/2026-12-24-leon3-qemu/`; copied controlled ELF/BIN to `releases/boot/leon3-qemu/`; built the scope-honest development boot package `releases/rfos-leon3-qemu-dev-boot-2026-12-24.zip` (README, SHA256SUMS, ELF, BIN).
- Fixed self-test-support issue RF-010 (`wait_physical_tick_and_advance` now resynchronizes `physical_tick_accounted` to `rf_timer_irq_count` after observing an interrupt; selftest-only, no kernel change) before the frozen evidence capture.
- Added ADR-0008, supplementary emulator trace `requirements/Trace-QEMU.csv` (QEMU-01..QEMU-16), boot port README, evidence bundle README and package README.
- Updated registers and documentation for the emulator development increment while deliberately leaving `CMakeLists.txt`, `requirements/Trace.csv`, host source/tests/tools and controlled host evidence unchanged. Current register counts: defects 18, risks 15, hardware dependencies 16, software dependencies 12, migration 15, changes 14, evidence 21, config baseline 58; normative trace remains 58 rows (20 HOST / 38 OPEN).

## Verified

### Host simulation baseline (`0.2.0-host`, unchanged)

- `python3 -B tools/verify.py --out build/verify` on macOS 27.2.1 arm64, AppleClang 21.0.0, CMake 4.5.2, Ninja 1.13.2, Python 3.9.6: driver exit 0; **16/16 CTest passed in Debug, Release and Sanitized** (`-O1 -fsanitize=address,undefined`), 48 executions of 16 distinct cases; no warnings under strict flags; normalized inputs 44 files unchanged during run; UTC `2026-12-24T18:10:14.146429Z`–`18:10:28.901438Z`; verification JSON SHA-256 `f14e4077df1883b191877377d65d015d647f28630eaab9da73755db39171cf2d`.
- Trace check: every HOST requirement maps to executed CTest names and every CTest name maps back to a HOST requirement; 20 HOST / 38 OPEN.
- Clang Static Analyzer: 24 host translation units, no diagnostics.
- `tests/hil/test_screen.py`: 2/2 synthetic parser tests passed (not HIL evidence).
- Baseline reproductions logged: R-FOS baseline fairness fails at line 44 with B served before A; baseline pool probe returns `RF_OK` for a one-byte overrun; REVE-OS audit harness reproduces tick wrap, finite-timeout-to-forever, timer re-entrancy and reset handle alias; REVE-OS shimmed CTest 8/8 passed (audit-only shims, not product evidence).
- Draft GR740 assembly syntax check: GNU as 2.43 produced ELF32 MSB SPARC relocatable `startup.o` (808 B, SHA-256 `3a3eb6db…`) and `trap_table.o` (11,844 B, SHA-256 `ed4d8e54…`); **assembly only**.
- After the QEMU development increment, host evidence hashes and the 44 normalized source-input hashes still match the controlled `releases/verification.json` (`requirements/Trace.csv` SHA-256 unchanged `a624fae7c085f5ab62fc26663dab65206b349b26dfad31244e3c37ebf9d2a185`).

### LEON3/QEMU development boot increment (`dev-leon3-qemu`, emulator only)

- Environment: same macOS 27.2.1 arm64 host with locally built GNU GCC 14.2.0 `sparc-elf`, GNU binutils 2.43 and Homebrew QEMU 11.2.0 `qemu-system-sparc` (`/opt/homebrew/bin`).
- Build: `ports/leon3/build.sh` with strict warnings-as-errors freestanding flags and `-mflat -msoft-float`; two clean builds in separate directories produced byte-identical `rfos-leon3.elf` (253,936 B, SHA-256 `777de56a5d06ae676715fcec0cfc1627fbfdee5165a1d1a6420c6fe73eae2df3`) and `rfos-leon3.bin` (45,056 B, SHA-256 `e5c6d2f70a4ccec0ffbc8f653c8f652126792b33e353efbcadd2b43c8e1aae9b`).
- ELF layout: ELF32 MSB SPARC EXEC, entry `0x40000000`; `.text` `0x40000000` size `0x9d49`, `.data` `0x40009d50` size `0xc`, `.trap_table` `0x4000a000` size `0x1000`, `.bss` `0x4000b000` size `0x4c9b0`; text 44,361 / data 12 / bss 313,776 bytes; static scheduler stack 16 KiB, IRQ/trap stack 8 KiB, 32 × 8 KiB task stacks.
- Boot: `python3 -B ports/leon3/capture_evidence.py --runs 10`, UTC `2026-12-24T18:54:18.803946Z`–`2026-12-24T18:54:21.284873Z`; canonical serial transcript 1,192 B SHA-256 `9b9850ebaf833633d30418752900e9d0b7f0626f904cbe0c00efa57d434d6e82`; **12/12 phases passed** (trap/timer/ICC, emulated timer -> cooperative sleep wake, dispatch, notifications, semaphores, inheritance/FDIR, waiter ordering, timers/boundary, FDIR, pool, queue/storage/logical-IRQ, 32-task stress); final line `final_timer_irqs=16 swi=1 unexpected=0`.
- Repeatability: canonical + 10 repeat runs all runner exit 0 and all 12 phases pass; unique normalized functional transcript = 1 (SHA-256 `014bc9918583c58f86697a5f15dd6e2fb170f36c4f21dd4371c97297338097d8`); unique raw transcripts = 2 because final emulated GPTimer count was 16 (canonical + 9 repeats) or 17 (1 repeat). Raw timer counts are uncalibrated and host/QEMU-scheduling dependent.
- Controlled dev artifacts/package: `releases/boot/leon3-qemu/rfos-leon3.elf`, `rfos-leon3.bin`, `README.md`, `SHA256SUMS`; `releases/rfos-leon3-qemu-dev-boot-2026-12-24.zip` (97,287 B, SHA-256 `49ff35c79c5cf9e91828c02897ea4ef94515862f3562ba00e42be955dea3fef3`).
- Evidence JSON: `target_verification.json` SHA-256 `88424e085dd7673ab71747048f9be2d78fded5287ecbaa4347b7f494cafb3174`, schema `rfos-leon3-qemu-evidence-1`, `result: PASS`, with explicit `not_verified` list. Linked supplementary trace `requirements/Trace-QEMU.csv` has QEMU-01..16.

## Not verified

- **GR740/LEON4 target** C compile/link/runtime, approved board BSP, approved GR740 emulator/board boot or hardware execution. The QEMU `leon3_generic` image is not a GR740/LEON4 target port and closes no normative requirement.
- Pre-emptive scheduling, asynchronous timer/IRQ delivery, register-window spill/fill, FPU context, nested/spurious IRQ handling, MMU/MPU, stack guards/high-water, ECC, cache/DMA and multicore interference. The QEMU dev port is cooperative, flat-register and unguarded.
- Calibrated tick/fine-counter accuracy, drift, interrupt/context latency, response-time/WCET bounds or HIL five-metric traces.
- Persistent storage/power-loss atomic commit, hardware watchdog/output inhibit, reset cause/fault-log retention, independent fault-domain behaviour.
- Bootloader trust/authentication, secure update/anti-rollback, command authentication/replay defense, key provisioning/rotation/revocation, telemetry/command canonical vectors.
- Mission supervisor/mode matrix, ADCS/EPS/thermal/comms/payload functions, PDHU/FPGA/DMA/compression/storage/downlink, redundant OBC/fencing.
- HIL execution, long-duration soak/fault coverage, Windows fiber build/tests, Zig/Cortex-M7 object checks.
- Independent/accredited verification, standards compliance (ECSS/NASA/DO-178C/MISRA/CERT), cryptographic certification, flight qualification/readiness.
- RF-004 dedicated near-`UINT64_MAX` missed-counter boundary test (source-inspection-only verification; gap OPEN).

## Defects

- **Fixed and host-verified (2):** RF-002 waiter ordering; RF-003 pool guard coverage/quarantine.
- **Fixed and emulator-dev verified (1):** RF-010 self-test helper timer-count accounting (QEMU dev self-test support only; no kernel change).
- **Implemented/inspection-verified with open test gap (1):** RF-004 missed-counter saturation.
- **Partially fixed, host portion verified (2):** RF-001 host/CMake portability (QEMU LEON3 dev demo is not a GR740 target port; Windows and GR740 target OPEN); RF-008 POSIX verification tooling (QEMU dev runner is emulator scope only; Windows/GR740 target NOT EXECUTED).
- **Tracked/superseded (1):** RF-009 upstream REVE-OS storage-wrap audit claim not reproducible.
- **Open design/scope limitations (3):** RF-005 single held mutex/no blocking while holding; RF-006 volatile HAL/no persistence/hardware IRQ; RF-007 boot/security/mission/PDHU gaps.
- **External archive findings unresolved (8):** REV-001..REV-008 in REVE-OS (foundation not selected; not remediated).
- Full structured records, reproduction, impact, correction, verification method and closure status are in `registers/defects.csv`.

## Dependencies

- **Hardware (unavailable for GR740/flight):** approved GR740 board/revision/schematics/TRM/errata/memory/clock/reset/IRQ maps; fitted devices/transceivers; HIL bench/probes/calibrated time reference/fault injectors; NVRAM/flash storage; redundancy arbiter/readback/independent domains; root of trust/key store; TN-Scan-1 sensor/actuator/ADC/EPS/thermal/comms/payload/FPGA/PDHU interfaces. QEMU `leon3_generic` is an emulator development substitute only, not GR740 silicon/board evidence.
- **Software/tools:** approved SPARC V8/LEON4 C compiler/linker/runtime (licence cleared) and approved GR740 emulator/board remain unavailable; local GCC 14.2.0 `sparc-elf`, GNU binutils 2.43 and QEMU 11.2.0 were used only for `dev-leon3-qemu` (SD-006, SD-010, SD-012; not flight-approved). Windows host toolchain for unverified fiber port; Zig absent (upstream cross checks not repeated). Present host tools recorded in `registers/software_dependencies.csv` and `releases/SBOM.md`.
- **Mission/assurance:** orbit/mission phases, deadlines/WCET policy, autonomy/link-loss policy, safe attitude/power/thermal limits, payload rates/storage/downlink budget, telemetry/telecommand ICD/canonical vectors, threat model/key custody, assurance levels/standards tailoring, hazard analysis, independent reviewers and release authority.
- **Decision inputs:** board/revision and processor confirmation; approved toolchain; concurrency model decision (single mutex vs multi-lock/ceiling); pre-emption/window/FPU/clock architecture for real hardware; redundancy architecture; security crypto/root of trust; licence/reuse clearance for R-FOS archive code.

## Next engineering milestone

**M1 — Target Readiness Gate** (blocked on external inputs): obtain approved board/revision/TRM/schematics/maps, approved SPARC C compiler/linker/runtime and approved GR740 emulator/board. Then:
1. compile core freestanding with `RF_OBJECT_ONLY` + approved flags, zero warnings, reproducible toolchain;
2. integrate board BSP startup/trap/link contract, build reviewed loadable development image with pre-emption, window/FPU and calibrated timer design;
3. boot to controlled idle in approved GR740 emulator/board; bring up timer/IRQ/console test path; run witnessed target smoke tests (reset/stack bounds, trap table, window spill/fill, pre-emptive timer IRQ, context switch), record raw evidence;
4. exit M1 only with reproducible target build, reviewed memory/trap/stack map, deterministic boot and witnessed smoke traces; then proceed to HIL-01/03/04 and target kernel/FDIR implementation.

The existing LEON3/QEMU development boot demonstrates a reproducible bootable R-FOS development image and emulator self-test only; it is not a substitute for M1 GR740 exit evidence. Optional safe parallel work while external inputs are pending: test Windows port on a Windows host; add an RF-004 saturation test seam; expand host negative-path coverage; extend emulator-scoped development tests without changing normative target claims. Do not invent GR740 board addresses, safe limits, crypto algorithms or target claims from the QEMU `leon3_generic` model. Final named deliverables (`R-FOS-COMPLETE.zip`, `R-FOS-HOST.zip`, `R-FOS-LEON4.zip`, `R-FOS-BOOT-LEON4.zip`, `R-FOS-KERNEL.zip`, PDF/XLSX reports) remain withheld until Flight Readiness gates close.
