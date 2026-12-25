# Flight Readiness Assessment — TN-Scan-1 / R-FOS 0.2.0-host + dev-leon3-qemu

Document FRA · Assessment date: 2026-12-24 · Baseline assessed: `R-FOS 0.2.0-host` (host simulation) + `dev-leon3-qemu` (emulator-scoped development boot)
**Verdict: NOT FLIGHT READY — NO TARGET AUTHORITY — NO FLIGHT RELEASE**

## 1. Assessment statement

R-FOS 0.2.0-host is an honest, host-simulation-verified software baseline; `dev-leon3-qemu` adds a separate, reproducible bootable development self-test image in QEMU `leon3_generic` only. Neither is a flight-operating system, spacecraft image, GR740/LEON4 target port, pre-emptive target kernel, timing result, secure boot implementation, independently assured product or qualified flight software. They must not be loaded on spacecraft hardware, used to control payloads/actuators/RF or represented as compliant with any aerospace software standard.

The host increment demonstrated deterministic kernel behaviours on macOS arm64 through 16 CTest cases in Debug/Release/ASan+UBSan, trace consistency (20 HOST / 38 OPEN), static analysis over 24 TUs, synthetic HIL parser tests and syntax-only assembly of two GR740 draft files. The separate LEON3/QEMU development increment built a reproducible freestanding SPARC V8 ELF/BIN with locally built GCC 14.2.0/binutils 2.43 and passed a 12-phase cooperative flat-register boot self-test in QEMU 11.2.0 `leon3_generic`, including emulated GPTimer0 IRQ/ICC probing and canonical + 10 repeat runs with identical normalized functional output. These results do not transfer to GR740/LEON4 timing, physical interrupts, hardware persistence, security, radiation or mission operations.

This assessment is first-party engineering judgement by the programme (AI organisation); it is **not** an accredited independent review, safety sign-off or certification. Final named deliverables (`R-FOS-COMPLETE.zip`, `R-FOS-HOST.zip`, `R-FOS-LEON4.zip`, `R-FOS-BOOT-LEON4.zip`, `R-FOS-KERNEL.zip`, PDF/XLSX qualification reports) are deliberately withheld.

## 2. Readiness by domain

| Domain | Evidence available | Readiness | Blocking gap |
|---|---|---|---|
| Host kernel/API simulation | 16 tests × 3 configs pass; trace/static analysis; evidence JSON | **Host baseline verified** | Not target; known restrictions (single mutex, no memory protection, inspection-only RF-004 gap, Windows unexecuted) |
| LEON3/QEMU development boot demonstrator | QEMU `leon3_generic` 12-phase self-test pass; reproducible ELF/BIN; canonical + 10 repeats (normalized functional transcript identical); scope-honest dev package | **Emulator dev demo only** | Cooperative flat-register port, QEMU addresses, uncalibrated GPTimer counts; not GR740/LEON4, not pre-emptive, no windows/FPU/MMU/ECC/security/timing; locally built GCC/QEMU dev tools unapproved |
| Target GR740/LEON4 port | Draft `.S` assembled syntax-only; linker contract text; QEMU LEON3 dev boot is separate | **Not ready / not started for GR740** | No approved board/TRM/maps, no approved SPARC C compiler/runtime, no GR740 BSP/loadable image or approved emulator/board; QEMU `leon3_generic` is not a GR740 model |
| Pre-emption, traps, timing | Host single-active-task model only | **Open** | Physical IRQ/trap/context/window/FPU code; calibrated HIL; WCET/response analysis |
| Memory protection/ECC/DMA | Guarded static pool diagnostics only | **Open** | MPU/MMU partitions, stack guards, ECC reporting/quarantine, DMA containment; HIL fault injection |
| Persistent storage/recovery | 4096-byte volatile RAM model | **Open** | NVRAM/flash driver, power-fail journal/atomic commit, reset cause/log/link-timeout retention |
| FDIR/watchdog | Host latch, monitor, simulated injection tested | **Host only** | Independent hardware watchdog/output inhibit, persistent fault log, fault campaigns |
| Boot trust and update | Architecture/requirements only | **Not implemented** | Immutable verifier, crypto provider, signed image/update, anti-rollback, recovery, key custody, power-cut tests |
| Command/data security | Architecture/requirements only | **Not implemented** | Authentication, role/epoch/sequence replay defense, key service, canonical byte vectors; threat model approval |
| Mission FSW services | Design allocation only | **Not implemented** | Supervisor mode matrix, ADCS/EPS/thermal/comms/payload validation and bounded control, safe limits/ICDs |
| Payload/PDHU | Architecture/requirements only | **Not implemented** | FPGA/DMA acquisition, descriptor/credit protocol, compression/storage integrity, priority/retry/downlink, HIL |
| Redundant OBC/fencing | Architecture/requirements only | **Not implemented** | External arbiter/epoch/readback hardware, peer protocol, checkpoint freshness, split-brain HIL |
| HIL and timing evidence | Procedure + synthetic parser fixtures | **Not executed** | Board, probes, calibrated external time reference, injectors, witnesses; no raw captures |
| Assurance/compliance | Preliminary applicability matrix/risk register | **No compliance claim** | Approved tailoring, hazard analysis, coverage, independence, tool qualification, standards review |
| Configuration/release | Hashes, evidence bundle, SBOM, registers | **Interim baseline only** | Final packaging/release authority withheld; licence/reuse rights to confirm |

## 3. Quantitative status without readiness inflation

- Normative requirements: 58 total — **20 HOST** (host-simulation behaviours) and **38 OPEN**. No row is closed by the QEMU development boot.
- Supplementary emulator trace: `requirements/Trace-QEMU.csv` QEMU-01..QEMU-16, all scoped `QEMU-DEV`; evidence is emulator development only.
- Host verification: **16 distinct CTest cases** passed in Debug, Release and ASan+UBSan (48 executions, not 48 independent cases); 24 host TUs static-analyzed with no diagnostics; synthetic parser 2/2.
- LEON3/QEMU development boot: **12/12 phases** passed in canonical + 10 repeat runs; two clean builds byte-identical (ELF SHA-256 `777de56a…`, BIN `e5c6d2f7…`); normalized functional transcript unique (raw timer counts 16/17 uncalibrated). No GR740 target, pre-emption, timing, security or flight credit.
- Defects: 2 baseline defects fixed and host-verified (RF-002, RF-003); RF-010 fixed/verified for the QEMU self-test helper only; RF-004 implemented/inspection-verified with boundary test gap; 2 partially fixed host portability items (RF-001, RF-008; GR740 target still absent); remaining open limitations RF-005–RF-007; 8 REVE-OS findings remain external/unremediated.
- Risks: 15 open, of which Critical/High-severity items include RSK-001, RSK-002, RSK-007, RSK-008, RSK-010, RSK-013 and RSK-015 (QEMU dev evidence mistaken for target/flight credit).

No percentage of "flight readiness" is computed from these counts; the verdict is categorical.

## 4. Flight-readiness gates and exit criteria

All gates below are **OPEN** and must close with evidence before any flight claim or release:

| Gate | Required closure evidence | Status |
|---|---|---|
| G1 Mission, hazard and requirements baseline | Approved mission CONOPS/ICDs, hazard analysis, safety-criticality allocation, safe thresholds/autonomy policy, budgets, standards tailoring; trace including hazards | **OPEN** |
| G2 Hardware and toolchain freeze | Approved board/revision/schematics/TRM/errata/maps/BOM, approved SPARC C compiler/linker/runtime with licence clearance, emulator/bench | **OPEN** |
| G3 Target kernel/BSP verification | Target C compile/link reproducible; boot to idle; trap/window/FPU/IRQ/context/static stack/MPU/ECC/DMA implementation; calibrated target tests; independent review | **OPEN** |
| G4 Time and reliability evidence | HW tick/fine counter calibration/drift; pre-emption/timing measurements; WCET/response analysis with bounded uncertainty; long-duration soak/fault coverage and witnesses | **OPEN** |
| G5 Persistence, watchdog and FDIR | NVRAM/flash power-fail journal, reset/fault log retention; independent watchdog and output inhibit readback; FDIR mode/recovery tests | **OPEN** |
| G6 Boot trust, update, command/key security | Immutable boot/authentication/recovery; signed update/anti-rollback; authenticated commands/replay defense; key handles/custody; negative/power-cut/security tests; independent security assessment | **OPEN** |
| G7 Mission functions and PDHU | Supervisor/ADCS/EPS/thermal/comms/payload implementations and HIL; descriptor-only PDHU with FPGA/DMA integrity/containment, storage/downlink; saturation proofs | **OPEN** |
| G8 Redundancy and fencing | Approved arbitration hardware/epoch/readback; peer/checkpoint freshness; split-brain/stale/ambiguous HIL; common-cause analysis | **OPEN** |
| G9 Independent verification, assurance and release | Accredited/independent review of all evidence; trace/hazard/coverage closure; deviations dispositioned; controlled release, reproducible build, SBOM, signed approval | **OPEN** |

## 5. Conditions that would change the verdict

The verdict can only move from NOT FLIGHT READY after G1–G9 close, evidence is archived and independently witnessed, and the responsible mission/safety/security authority authorizes release. Host-simulation and emulator-development milestones (e.g., more CTest cases, Windows verification, QEMU LEON3 development-boot features, code cleanup) do not change flight readiness and must not be presented as progress toward flight qualification.

## 6. Programme decision

- Retain R-FOS 0.2.0-host as the controlled **host baseline** and `dev-leon3-qemu` as the separate **emulator-only development boot demonstrator** for the next increment.
- Do not produce GR740/LEON4 target/flight images, `R-FOS-BOOT-LEON4.zip` or any final release archive yet. The QEMU boot package `rfos-leon3-qemu-dev-boot-2026-12-24.zip` is development-scope only and confers no flight-readiness credit.
- Direct next effort to the Target Readiness Gate (M1): obtain approved hardware/toolchain/mission/security/assurance inputs, then implement and verify target BSP/compile/link/boot before HIL. (See [Plan.md](Plan.md).)
- Record this assessment and its limits in every release/hand-off; no marketing or compliance interpretation may upgrade it.
