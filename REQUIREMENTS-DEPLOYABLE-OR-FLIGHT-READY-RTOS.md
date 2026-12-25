# Requirements for a Deployable or Flight-Ready RTOS

**Programme:** Rêve Flight Operating System (R-FOS) — TN-Scan-1  
**Status:** Requirements baseline derived from the controlled R-FOS 0.2.0-host baseline and dev-leon3-qemu increment (2026-12-24)  
**Current verdict:** **NOT DEPLOYABLE ON REAL HARDWARE — NOT FLIGHT READY**

This document defines the hardware-based and software-based requirements that must be met before R-FOS can be called a production-deployable RTOS on real target hardware or a flight-ready RTOS. Mission-specific TN-Scan-1 flight functions and the formal G1–G9 readiness gates are in the companion document [TN-SCAN-1-FLIGHT-READINESS-REQUIREMENTS.md](TN-SCAN-1-FLIGHT-READINESS-REQUIREMENTS.md).

---

## 1. Scope and definitions

### 1.1 Existing baseline

- `R-FOS/requirements/Trace.csv` is the normative requirement register: **58 rows — 20 HOST, 38 OPEN**.
- HOST means verified only in host simulation. QEMU `leon3_generic` checks in `R-FOS/requirements/Trace-QEMU.csv` (16 `QEMU-DEV` rows) are supplementary emulator-development evidence and close no normative requirement.
- The existing LEON3/QEMU image is a **cooperative, flat-register SPARC V8 development self-test** using emulated GPTimer0, polled UART, simulated storage/logical IRQs and unguarded static stacks. It is not a target BSP and provides no timing, hardware, security or flight credit.

### 1.2 Two readiness levels

| Level | Meaning | Requirements |
|---|---|---|
| **Production-deployable on real hardware** | Controlled RTOS running on an approved target board, with real drivers, protection, persistence, watchdog, update security, verified timing and release control, used for a defined non-flight operational product | All of Section 2 (hardware) and Section 3 (software) below, plus applicable safety and licence approvals |
| **Flight-ready** | Additionally qualified for the TN-Scan-1 spacecraft mission with mission functions, redundancy/fencing, PDHU and independent assurance | All requirements in this document **and** all requirements/gates in the companion TN-Scan-1 flight-readiness document |

A QEMU-only, host-only or fresh-rebuild result does not satisfy either level.

---

## 2. Hardware-based requirements

These are things the target platform, board, devices and test bench must provide or support. The programme cannot close them with software alone.

| ID | Requirement | Minimum acceptance evidence | R-FOS trace / gate |
|---|---|---|---|
| **H-A1** | **Approved target board and processor.** Frozen board revision, processor selection (GR740/LEON4 or other chosen device), schematics, TRM, errata, memory map, clock/reset tree, interrupt map, fitted-device BOM and accessible target board. | Controlled hardware baseline; board-identity record; approved schematic/TRM/errata/memory/clock/reset/IRQ documents; physical board available | H04; G2 |
| **H-A2** | **Protection and memory hardware.** MMU/MPU with executable-permission support, ECC memory/controller, DMA containment/IOMMU or equivalent, cache-coherency mechanisms, and memory-map regions for code/data/stacks/peripherals. | Hardware feature audit against the frozen BOM/docs; verified ability to trap illegal accesses and contain DMA | M03–M04, K11; G4 |
| **H-A3** | **Timing hardware.** Stable oscillator, monotonic fine counter, hardware timer/tick source, watchdog timer and a calibrated external time reference for HIL measurement. | Datasheet/specification plus HIL measurement of counter/tick accuracy and drift against the external reference | K12, F02, V03; G4 |
| **H-A4** | **Persistent and safe-state hardware.** NVRAM/flash with defined power-fail behaviour, reset-cause retention, independent hardware watchdog with reset path, and independent output-inhibit hardware that cannot be overridden by ordinary software. | Power-cut/reset tests and independent inhibit readback on the real board; hardware evidence that inhibits are independent of the CPU | F02–F04, P03; G5 |
| **H-A5** | **Physical interfaces.** Fitted UART, SPI, I²C, CAN, GPIO, ADC, PWM, RTC, SpaceWire, Ethernet and CAN FD interfaces only where actually fitted; unfitted capabilities clearly identified. | Frozen fitted-device list/BOM and interface ICDs; loopback/device/HIL tests for each fitted interface and rejection tests for absent interfaces | H02–H03 |
| **H-A6** | **Boot and security hardware.** Immutable boot ROM/trust anchor, secure key storage or protected key handles, write-protect/fuse capability where applicable, and protected update storage. | Hardware/security architecture review; key-provisioning and readback evidence; verification that protected keys/storage cannot be read or altered by ordinary software | B01–B03, S01–S02; G6 |
| **H-A7** | **Verification equipment.** Approved target board and HIL bench, probes, fault injectors, power-cut equipment, calibrated time reference and independent witness access. | HIL readiness review; calibration certificates/records; documented test setup. QEMU `leon3_generic` is not an acceptable substitute for target evidence | V03–V04; G4 |

---

## 3. Software-based requirements

These are engineering deliverables owned by the R-FOS programme/development team. Several require the hardware above and therefore cannot close until it is available.

| ID | Requirement | Minimum deliverables and acceptance evidence | R-FOS trace / gate |
|---|---|---|---|
| **S-A1** | **Approved toolchain and reproducible build.** Approved SPARC V8 compiler, linker and runtime with confirmed licence; controlled build scripts; reproducible ELF/BIN from frozen sources. | Toolchain version/approval and licence record; clean reproducibility runs producing byte-identical images; controlled build instructions | G2 |
| **S-A2** | **Real pre-emptive kernel and BSP.** Reset/startup, full trap/vector table, register-window spill/fill, FPU ownership, physical interrupt mask/restore and nesting, timer-driven pre-emption, robust context switch, static guarded task/exception stacks, idle context and exception handling. | Target-compiled and linked image booting on approved hardware; HIL nested-interrupt/trap, pre-emption, stack-guard and context tests; code review | K10–K13, J02–J03, B01; G3 |
| **S-A3** | **Memory-protection software.** Configure MPU/MMU partitions and executable permissions; stack guards and high-water monitoring; DMA containment policy; ECC corrected/uncorrectable reporting and faulty-region quarantine. **Requires H-A2.** | HIL illegal-read/write/execute and DMA-containment tests; ECC injection and quarantine tests; partition map under configuration control | M03–M04, K11; G4 |
| **S-A4** | **Real HAL and drivers.** Reviewed drivers for every fitted interface, cache/DMA coherence handling, calibrated timer/fine counter, watchdog supervision, reset-cause/fault-log retention and power-fail-safe NVRAM/flash journal/atomic commit. **Requires H-A3–H-A5.** | Driver requirements/ICD trace; HIL equipment/loopback tests including error paths, power cuts, stuck CPU and watchdog expiry; calibration results | H02–H03, F02–F04, P03, K12; G4–G5 |
| **S-A5** | **Boot, update and security software.** Bootloader image authentication, primary/recovery retry logic, signed staged updates, atomic anti-rollback state, command authentication, role binding, freshness/replay rejection, isolated key-handle lifecycle and non-secret audit records. **Requires H-A6.** | Negative/security tests, power-loss-at-every-commit tests, invalid-image/reset-storm tests, key custody/rotation/revocation review and independent security assessment | B01–B03, S01–S02, F10; G6 |
| **S-A6** | **Kernel/IPC service completion.** Blocking queue waits with cancellation, shared event groups, versioned interprocessor messages with sequence checks and finite backpressure, and resolution of current single-mutex/priority-inheritance/locking and concurrent-ISR limitations. | Requirements and API updates; unit/integration/stress tests; target/HIL tests where hardware/concurrency is involved; traceability to I05–I06 and defect closure | I05–I06; RF-005 / KI-03 |
| **S-A7** | **Verification, assurance and release software.** Target and HIL test automation, fault-injection campaigns, calibrated latency/switch/execution and WCET/response-time analysis, required structural coverage, SBOM, hashes, traceability and controlled release records. | Approved verification plan; reproducible execution; archived raw evidence; independent review and formal release approval | V03–V05; G4, G9 |

---

## 4. Ownership: who must provide what

### 4.1 Client / organisation / suppliers must provide

1. Approved target hardware, board revision and physical or remote HIL access.
2. Board documentation: schematics, TRM, errata, memory/clock/reset/IRQ maps, fitted-device BOM and interface ICDs.
3. Approved target toolchain and licence clearance for toolchain and R-FOS reuse/distribution.
4. Safety, timing/response, memory-partition and operational-use policies.
5. Security policy, threat model, key-custody/provisioning rules and security approval authority.
6. HIL equipment and calibrated external time reference.
7. Independent verification/assurance body, standards tailoring decisions and formal release authority.

### 4.2 R-FOS development team / agent deliverables

1. Kernel, BSP, HAL, drivers, boot/update/security software, IPC service completion, test automation and documentation.
2. Build scripts, reproducibility checks, traceability updates, defect/risk/evidence registers and release evidence packages.
3. Evidence preparation and execution support for target/HIL campaigns.

The development team cannot supply physical boards, certify its own work as independent verification, own production cryptographic keys or approve flight/security policy.

---

## 5. Closure rule and current blockers

A requirement is closed only when:

1. The implementation exists in the controlled baseline and is traceable to the requirement.
2. Its defined verification method has been executed on the approved target/HIL with archived raw evidence and uncertainties stated.
3. The evidence has been reviewed by the required independent authority.
4. Configuration baseline, SBOM, hashes, registers and release records are updated.

**All 38 normative OPEN rows remain open:** K10–K13, M03–M04, I05–I06, J02–J03, H02–H04, F02–F11, P01–P04, B01–B03, S01–S02, R01–R02, V01 and V03–V05.

**Current blockers:** no approved GR740/LEON4 board or access, no board documentation controlled for the programme, no approved target toolchain/licence clearance, no HIL bench or calibrated timing reference, no security policy/key custody, no mission ICDs/safe limits and no independent verifier or release authority.

Until these are provided, only engineering work and host/QEMU-scoped development evidence are possible. No production-deployable or flight-ready claim may be made.
