# TN-Scan-1 Flight Readiness Requirements

**Mission:** TN-Scan-1 Earth-observation programme  
**Platform:** R-FOS on approved spacecraft OBC (GR740/LEON4 candidate only — not yet approved)  
**Status:** **NOT FLIGHT READY — NO TARGET AUTHORITY — NO FLIGHT RELEASE**

This document records the mission-specific requirements and formal flight-readiness gates that must close before R-FOS can be represented as TN-Scan-1 flight software or included in a flight release. General production-deployable and flight-ready hardware/software requirements are in [REQUIREMENTS-DEPLOYABLE-OR-FLIGHT-READY-RTOS.md](REQUIREMENTS-DEPLOYABLE-OR-FLIGHT-READY-RTOS.md).

---

## 1. Current status

- Normative register `R-FOS/requirements/Trace.csv`: **58 requirements — 20 HOST, 38 OPEN**.
- QEMU development trace `R-FOS/requirements/Trace-QEMU.csv`: **16 QEMU-DEV** emulator-only checks; these close **no** normative requirement and confer no flight credit.
- Flight Readiness Assessment (`R-FOS/docs/Flight-Readiness-Assessment.md`): **NOT FLIGHT READY**; gates **G1–G9 all OPEN**.
- No flight deliverables exist or may be issued: `R-FOS-COMPLETE.zip`, `R-FOS-HOST.zip`, `R-FOS-LEON4.zip`, `R-FOS-BOOT-LEON4.zip`, `R-FOS-KERNEL.zip` and certification-style PDF/XLSX reports remain withheld.
- The boot package `R-FOS/releases/rfos-leon3-qemu-dev-boot-2026-12-24.zip` is explicitly an emulator-scoped development package, not `R-FOS-BOOT-LEON4.zip` or any flight image.

---

## 2. TN-Scan-1 flight-readiness gates

All gates must close with archived evidence and independent review before any flight claim or release.

| Gate | Required closure evidence | Status |
|---|---|---|
| **G1 — Mission, hazard and requirements baseline** | Approved mission CONOPS and ICDs; hazard analysis; safety-criticality allocation; safe thresholds and autonomy policy; timing/data budgets; applicable standards tailoring; traceability including hazards. | **OPEN** |
| **G2 — Hardware and toolchain freeze** | Approved OBC board/revision, schematics, TRM, errata, memory/clock/reset/IRQ maps, BOM; approved SPARC C compiler/linker/runtime with licence clearance; approved emulator/bench and HIL setup. | **OPEN** |
| **G3 — Target kernel/BSP verification** | Reproducible target compile/link; boot to idle on approved hardware; trap table, register-window/FPU context, physical IRQ masking/nesting, pre-emptive context switching, static guarded stacks, MMU/MPU, ECC, DMA containment and exception recovery implemented and verified. | **OPEN** |
| **G4 — Time and reliability evidence** | Hardware tick and fine-counter calibration/drift; interrupt, switch, scheduling and execution latency; WCET/response-time analysis with bounded uncertainty; long-duration soak and fault coverage with independent witnesses. | **OPEN** |
| **G5 — Persistence, watchdog and FDIR** | NVRAM/flash power-fail journal and atomic commit; reset/event cause and fault-log retention across reset; independent hardware watchdog and output-inhibit readback; FDIR mode/recovery tests. | **OPEN** |
| **G6 — Boot trust, update and command/key security** | Immutable boot verification; primary/recovery image authentication with bounded retries; signed update staging and atomic anti-rollback; authenticated commands with role/freshness/replay protection; key-handle provisioning, rotation and revocation; negative, power-cut and independent security tests. | **OPEN** |
| **G7 — Mission functions and PDHU** | Mode supervisor; ADCS, EPS, thermal, communications and payload functions implemented and verified; descriptor-only PDHU with reviewed FPGA/DMA acquisition, integrity/containment, persistent storage and downlink scheduling; saturation/fault proofs. | **OPEN** |
| **G8 — Redundancy and fencing** | Approved arbitration hardware, epoch state and enable/inhibit readback; peer/checkpoint freshness protocol; split-brain, stale-epoch and ambiguous-grant HIL tests; common-cause analysis. | **OPEN** |
| **G9 — Independent verification, assurance and release** | Accredited/independent review of all evidence; trace, hazard and coverage closure; deviations dispositioned; controlled reproducible release, SBOM, hashes and signed release authorization. | **OPEN** |

---

## 3. Normative requirement allocation

All rows below are **OPEN**. Exact statements are in `R-FOS/requirements/Trace.csv`; this section groups them by flight-readiness domain.

### 3.1 Kernel scheduling, timing and interrupts

| ID | Requirement | Verification required | Gate |
|---|---|---|---|
| K10 | Preempt on physical interrupt and restore integer/floating register windows and interrupt state | HIL trap nesting and worst-case phase | G3, G4 |
| K11 | Use statically assigned guarded task and exception stacks and idle context | HIL guard and stack high-water measurement | G3 |
| K12 | Provide independent monotonic fine counter and hardware tick with calibrated drift | HIL counter calibration | G4 |
| K13 | Meet assigned response budgets under DMA and multicore interference | Worst-case execution/response analysis plus HIL | G4 |
| J02 | Mask and restore interrupt level and defer ISR work via bounded queue | HIL nested and spurious IRQ tests | G3 |
| J03 | Record exception context and isolate or reset on invalid restore | HIL trap campaign | G3 |

### 3.2 Memory protection, ECC and DMA

| ID | Requirement | Verification required | Gate |
|---|---|---|---|
| M03 | Enforce memory partitions, executable permissions and DMA containment | HIL illegal-access and DMA tests | G3, G4 |
| M04 | Report corrected and uncorrectable errors and isolate faulty regions | HIL ECC injection | G3, G4 |

### 3.3 IPC and interprocessor services

| ID | Requirement | Verification required | Gate |
|---|---|---|---|
| I05 | Support shared event groups and blocking queue waits with cancellation | Waiter-ordering and timeout tests | G3 |
| I06 | Exchange versioned interprocessor messages with sequence checks and finite backpressure | HIL peer-loss tests | G3, G8 |

### 3.4 Hardware abstraction, drivers and board ABI

| ID | Requirement | Verification required | Gate |
|---|---|---|---|
| H02 | Provide reviewed UART, SPI, I²C, CAN and GPIO drivers where fitted and reject unsupported capabilities | HIL physical loopback and error-path tests | G3 |
| H03 | Integrate ADC, PWM, RTC, SpaceWire, Ethernet and CAN FD only where fitted | HIL equipment/ICD tests | G3 |
| H04 | Freeze board ABI, reset, clock, interrupt and linker inputs from controlled documents | Manufacturer and board review | G2, G3 |

### 3.5 FDIR, persistence and watchdog

| ID | Requirement | Verification required | Gate |
|---|---|---|---|
| F02 | Supervise critical heartbeats and independent watchdog without unconditional kicks | HIL stuck-CPU and watchdog-expiry tests | G5 |
| F03 | Retain reset cause, fault log, overflow and link timeouts across reset | HIL reset and power-cycle tests | G5 |
| F04 | Sequence startup health gates, nominal, low-power, safe, emergency and recovery modes with output inhibits | HIL transition matrix | G5, G7 |

### 3.6 Mission functions

| ID | Requirement | Verification required | Gate |
|---|---|---|---|
| F05 | Validate time and status for star tracker, IMU, sun sensor, magnetometer and GNSS inputs | HIL stale/invalid sensor tests | G7 |
| F06 | Forward bounded requests to a dedicated controller for wheels and magnetorquers | HIL controller-loss tests | G7 |
| F07 | Monitor battery charge, voltage and current and shed loads while independent protection remains active | HIL brownout tests | G7 |
| F08 | Validate sensor ages and limit heater requests under certified safe policy | HIL hot/cold/open-circuit tests | G7 |
| F09 | Prioritise command and housekeeping above payload and supervise link timeout | HIL saturated-downlink tests | G7 |
| F10 | Encode versioned telemetry and validate addressed commands against canonical byte vectors | Cross-language canonical-vector tests | G6, G7 |
| F11 | Gate PAN multispectral and NIR initialisation, exposure, capture, health and metadata on readiness | HIL abort tests for each imaging mode | G7 |

### 3.7 PDHU and payload data handling

| ID | Requirement | Verification required | Gate |
|---|---|---|---|
| P01 | Isolate image bytes from the flight loop using descriptor-only control and separate buffer ownership | Path review and saturation analysis | G7 |
| P02 | Acquire via reviewed FPGA and DMA interfaces and verify length, metadata, sequence and CRC | HIL upset and truncated-transfer tests | G7 |
| P03 | Provide optional compression with integrity and persistent storage with recovery after power loss | HIL interrupted-commit tests | G5, G7 |
| P04 | Prioritise products and schedule retries within allocated downlink windows | Backlog and link-loss tests | G7 |

### 3.8 Boot, update and security

| ID | Requirement | Verification required | Gate |
|---|---|---|---|
| B01 | Initialise clocks, RAM, ECC and vectors before transferring to a validated kernel | HIL cold and warm boot | G2, G3, G6 |
| B02 | Authenticate primary and recovery images and bound retries with recorded failure and version | HIL invalid-image and reset-storm tests | G6 |
| B03 | Stage signed updates and persist anti-rollback state atomically after acceptance | HIL power loss at every commit point | G5, G6 |
| S01 | Authenticate commands, bind roles and reject modified, stale, duplicate or out-of-window inputs | Denied-action and reset-replay tests | G6 |
| S02 | Provision isolated key handles with rotation, revocation and non-secret audit records | Key-custody review and negative tests | G6 |

### 3.9 Redundancy and fencing

| ID | Requirement | Verification required | Gate |
|---|---|---|---|
| R01 | Permit only one fenced OBC to issue commands and inhibit both on ambiguous grant | HIL split-brain tests | G8 |
| R02 | Check peer configuration and checkpoint freshness before controlled recovery boot | HIL mismatch and stale-epoch tests | G8 |

### 3.10 Standards, verification and release

| ID | Requirement | Verification required | Gate |
|---|---|---|---|
| V01 | Tailor applicable standards through independent requirements and assurance review | Applicability and deviations review | G1, G9 |
| V03 | Measure switch, interrupt, scheduling and execution latency with traceable clock uncertainty | HIL flight-load measurement | G4 |
| V04 | Close long-duration fault coverage and target timing margins with independent witnesses | HIL duration and coverage campaign | G4, G9 |
| V05 | Control build, source, tests, reports, SBOM, traceability and hashes per release | Independent rebuild and release approval | G9 |

---

## 4. Inputs required from the mission/organisation

The programme cannot close the gates without these approved inputs:

1. **Mission:** TN-Scan-1 CONOPS, phase/mode definitions, mission deadlines, telemetry/telecommand packet standards, link budget, downlink windows and canonical byte-vector fixtures.
2. **Hazards and safety:** hazard analysis, safety-criticality allocation, safe thresholds, accepted autonomy limits, thermal/power limits and independent protection design.
3. **Hardware:** approved OBC/board revision, schematics, TRM, errata, memory/clock/reset/IRQ maps, fitted interfaces, payload FPGA/detector/DMA formats, arbitration/fencing hardware and HIL bench.
4. **Toolchain and licences:** approved SPARC V8 compiler/linker/runtime, toolchain qualification/approval and confirmed reuse/distribution rights.
5. **Timing and data:** response-time/WCET budgets and margin policy, tick/fine-counter calibration and time-distribution policy, image rates, storage budgets, compression policy and priority/retry rules.
6. **Security:** threat model, authentication/authorization policy, key custody/provisioning/rotation/revocation rules and physical trust anchor.
7. **Assurance:** applicable standards and tailoring, independent verification/assessment body, witness plan and formal release authority.

---

## 5. Exit criteria and release rule

Flight readiness can be claimed only when:

1. Every requirement in this document and the companion deployable/flight-ready requirements is closed with target/HIL evidence.
2. Gates **G1–G9** are closed, with hazards, traceability and coverage independently reviewed and deviations formally dispositioned.
3. The release is built reproducibly from the frozen configuration baseline with SBOM and hashes.
4. The responsible mission, safety, security and programme authorities authorize release.
5. Final deliverables are produced under their controlled names only after authorization.

**What does not count toward closure:** additional host tests, more QEMU boot repetitions, a fresh rebuild of the existing QEMU image, documentation-only changes, or first-party statements. These may improve development confidence but do not verify the target, timing, hardware, security or mission functions and do not change the **NOT FLIGHT READY** verdict.

---

## 6. Current open requirement IDs (all 38)

`K10, K11, K12, K13, M03, M04, I05, I06, J02, J03, H02, H03, H04, F02, F03, F04, F05, F06, F07, F08, F09, F10, F11, P01, P02, P03, P04, B01, B02, B03, S01, S02, R01, R02, V01, V03, V04, V05`
