# Programme Plan and Increment Roadmap

Baseline: `0.2.0-host` + `dev-leon3-qemu` development boot increment · Date: 2026-12-24 · Status: host-simulation increment and LEON3/QEMU emulator-only boot increment evidenced; GR740 target, HIL, mission and assurance phases OPEN.

## 1. Current position

Completed and verified (host simulation only): archive audits and foundation selection; portable POSIX host port + CMake; wait-order and pool-guard fixes with regressions; miss-counter saturation implemented (inspection-verified, boundary test gap); portable evidence driver; 24-TU static analysis; synthetic HIL parser tests; draft GR740 assembly syntax check; requirements/trace/registers/ADRs/docs 1–22 + FRA.

Completed and verified (QEMU `leon3_generic` development boot only, separate from GR740 target credit): freestanding SPARC V8 C compile/link with locally built GCC 14.2.0/binutils 2.43; reproducible ELF/BIN; cooperative flat-register BSP/trap/context port under `ports/leon3/`; 12-phase boot self-test on emulated GPTimer0 IRQ/trap path and kernel/FDIR/pool/IPC logic; canonical + 10 repeat runs with identical normalized functional transcript; QEMU evidence bundle and scope-honest development boot package. ADR-0008 records scope; no normative requirement closes.

Not started / blocked: **GR740/LEON4 target** approved C compile/link/boot and board execution, hardware HIL, physical drivers, persistence, boot/update security, command/key security, mission FSW functions, payload/PDHU, redundant OBC/fencing, independent assurance. 38 OPEN normative requirements remain; GR740/HIL/timing/security scope is unchanged.

## 2. Prioritised work breakdown and exit evidence

| Order | Work | Owner role | Exit condition | Current status |
|---|---|---|---|---|
| A0 | Audit both archives, preserve originals, reproduce findings, select foundation | Programme/audit | Hashed archives, audit reports, reproduced probes, ADRs | **Done** (host/archive evidence) |
| A1 | Establish portable host verification baseline | Verification/tools | Clean POSIX CMake build, tests ×3 configs, trace, static analysis, HIL parser fixtures, evidence JSON | **Done** |
| A2 | Fix reproduced baseline kernel defects | Kernel | Fairness regression fail→pass; pool head/tail/overrun/quarantine tests; RF-004 implemented + gap tracked | **Done host** (RF-004 boundary gap OPEN) |
| A3 | LEON3/QEMU development boot demonstrator | BSP/kernel/verification | Emulator-scoped build scripts; reproducible SPARC V8 ELF/BIN; boot self-test passes all phases; raw serial/repeatability evidence; scope-honest dev package; normative target requirements untouched | **Done emulator only** (QEMU `leon3_generic`; ADR-0008; not GR740/pre-emptive) |
| B0 | Secure mission/board/toolchain decision inputs | Systems/hardware | Approved board revision, schematics, TRM/errata, memory/clock/reset/IRQ maps, approved SPARC C compiler/BSP/runtime, HIL bench, mission ICDs/safe limits/security policy | **Blocked** (HW-001..016, RSK-002/008/010; local dev GCC/QEMU not approved target baseline) |
| B1 | Approved GR740 target C compile/link object gate | BSP/tools | Approved compiler builds core with `RF_OBJECT_ONLY`; reviewed board linker script/map; no runtime claim yet | **NOT EXECUTED for GR740** (LEON3/QEMU dev compile/link done separately) |
| B2 | GR740 BSP/HAL and context/trap port | BSP/kernel | Startup/reset, trap table, window/FPU save/restore, IRQ mask/restore, pre-emptive context switch, static guarded stacks/idle, calibrated timer/clock, loadable development image boots on approved GR740 emulator/board | **OPEN** for GR740 (K10–K12, J02–J03, B01); QEMU LEON3 cooperative demonstrator exists |
| B3 | Target kernel verification & timing analysis | Verification/kernel | Pre-emption, interrupt/trap nesting, context/window stress, memory partition/ECC, DMA/cache interference, calibrated five-metric HIL and WCET/response analysis with witnesses | **NOT EXECUTED** (K13, V03–V04, J03) |
| C1 | Persistent storage and reserved-state services | HAL/kernel | Power-loss-safe storage/journal/NVRAM, reset cause/fault log retention, link timeout, interrupted commit tests | **OPEN** (F03, B03, HW-013) |
| C2 | Boot trust, signed update, anti-rollback, recovery | Bootloader/security | Verified immutable boot chain, primary/recovery authentication, bounded retries, atomic anti-rollback, power-cut tests, independent security review | **OPEN** (B01–B03, S02) |
| C3 | Command/telemetry authentication, replay defense, keys, canonical vectors | Security/comms | Authenticated role-bound commands, persistent replay state, key handles/rotation/revocation/audit, cross-language byte-vector tests | **OPEN** (S01–S02, F10) |
| D1 | Mission supervisor and subsystem services | Flight/systems | Approved mode transition matrix, output inhibits, health gates, ADCS/EPS/thermal/comms validation and bounded requests, canonical telemetry, HIL transition matrix | **OPEN** (F04–F10) |
| D2 | Payload and PDHU domain | Payload/PDHU | Descriptor-only isolation, FPGA/DMA integrity/containment, compression/storage, product priority/retry, abort/backlog/power-loss HIL, saturation latency proof | **OPEN** (F11, P01–P04) |
| D3 | Redundant OBC arbitration/fencing | Avionics/supervisor | External arbiter/epoch/readback, peer config/checkpoint freshness, split-brain/stale/ambiguous/inhibit-failure HIL, no automatic switchback | **OPEN** (R01–R02) |
| E1 | Assurance and independent verification | Assurance/IV&V | Approved standards tailoring, hazard analysis, structural coverage, independent witnesses/review of all evidence, deviations disposition | **OPEN** (V01, V03–V05) |
| E2 | Controlled release and approval | Configuration/authority | Tagged clean source, SBOM, reproducible rebuild, hashes, trace closure, mission/security/safety approval, flight release authorization | **WITHHELD** until gates close |

## 3. Next engineering milestone (M1 — Target Readiness Gate)

The QEMU LEON3 development boot demonstrator is complete for what it is (emulator-scope cooperative development evidence), but it does not reduce the external-input critical path for GR740 target readiness:

1. **Inputs required (decision gate):** approved OBC/board selection and revision; GR740/LEON4 (or alternative) controlled TRM/errata, schematics, memory/clock/reset/interrupt maps; approved SPARC V8 C compiler/linker/runtime with licence clearance; approved emulator/ISS or board availability; TN-Scan-1 mission ICDs, timing budgets, safe limits, security policy/key custody and assurance tailoring.
2. **M1 implementation/evidence:** build core freestanding for the approved target with approved flags (`RF_OBJECT_ONLY`) and zero warnings; create/integrate board BSP startup/trap/linker map; link and boot to controlled idle in approved emulator or board; bring up timer tick, IRQ entry, minimal console/storage for test logging; execute first target smoke tests (reset/stack, trap table, window spill/fill, timer IRQ, pre-emptive context switch) and record raw evidence.
3. **M1 exit criteria:** target toolchain/link reproducible; loadable development image boots deterministically; smoke tests witnessed; memory map/stack/trap placement reviewed; no claim yet for full pre-emption/timing until B3 HIL closes. Meeting M1 unlocks HIL-01/HIL-03/HIL-04 and target kernel implementation. The LEON3/QEMU image may inform BSP structure for emulator smoke tests only and cannot satisfy GR740 M1 exit criteria.

Parallel optional work while inputs are pending (safe, non-speculative): run Windows port verification on an actual Windows host; add an internal test seam for RF-004 saturation near `UINT64_MAX` (without weakening public API); expand host negative-path coverage; toolchain/CI portability scripts; draft BSP interface documents for **review** (not target code) once board docs exist. Do not invent GR740 memory maps, register addresses, thresholds, crypto algorithms or safe limits from the QEMU `leon3_generic` model.

## 4. Dependencies and blockers

- **Hardware:** HW-001..016 (approved GR740 board/revision/TRM/toolchain/emulator/HIL, devices, ADCS/EPS/thermal/comms/payload interfaces, NVRAM, redundancy arbiter, root of trust, fault injectors). QEMU 11.2.0 `leon3_generic` and local GCC 14.2.0 `sparc-elf` exist only as development tools; neither is an approved GR740/LEON4FT baseline.
- **Software/tools:** approved SPARC V8/LEON4 C compiler and qualified runtime unavailable (SD-009; dev GCC 14.2.0 used only for QEMU dev boot); GR740-validated emulator/board unavailable (SD-010/HW-004; QEMU `leon3_generic` is not a GR740 model); SD-008 Zig not available; SD-007 Windows not executed. GNU binutils 2.43 built locally used for draft assembly syntax and QEMU dev link.
- **Mission/assurance:** TN-Scan-1 budgets, sensor/actuator specs, telemetry ICD/standard, payload data rates/storage/downlink, key custody/threat model, safe thermal/power/attitude limits, hazard analysis, standards tailoring, independent reviewers and release authority.
- **Decisions needing user/mission authority:** board/revision and target processor confirmation; approved toolchain; whether single-mutex model suffices for mission FSW or multi-lock/ceiling protocol is required; redundant OBC/arbiter architecture; security algorithms/key root; acceptance of host-only + emulator development basis for next increment; approval to acquire target board/HIL bench.

## 5. Planning rules and status honesty

- Each phase may have HOST evidence while its target exit remains OPEN; no phase is marked done based on simulation alone when its requirement is target/HIL.
- Plan/history must be updated with actual evidence at each increment; evidence IDs and hashes are recorded in `registers/evidence.csv` and `requirements/Trace.csv`.
- No final deliverable archive or flight release is authorized until E1/E2 exit criteria are met and independently approved.
