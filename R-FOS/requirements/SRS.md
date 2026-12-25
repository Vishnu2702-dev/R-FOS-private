# Software Requirements Specification — R-FOS 0.2.0-host

Document 04 · TN-Scan-1 Earth-observation programme · Rêve Spatial Aerospace
Status: Draft 1 for the controlled host-simulation increment (2026-12-24), with a separate emulator-scoped LEON3/QEMU development boot increment (`dev-leon3-qemu`) recorded outside this normative register. No flight or target verification claim.

## 1. Purpose and normative register

This specification states the requirements allocated to the R-FOS programme through the current increment. The **normative list is the machine-readable register [Trace.csv](Trace.csv)**; each row is a single "shall" statement with an owner directory and verification reference. This document defines scope, conventions, assumptions and unresolved allocations. If this text and `Trace.csv` diverge, `Trace.csv` controls and the discrepancy is a documentation defect.

`tools/verify.py` checks that every HOST row names at least one executed CTest case, that every CTest case is referenced by at least one HOST row, that every HOST owner directory exists, and that only the states `HOST` and `OPEN` appear in this register. The current normative register has **58 rows: 20 HOST and 38 OPEN** (IDs K01–K13, M01–M04, I01–I07, J01–J03, H01–H04, F01–F11, P01–P04, B01–B03, S01–S02, R01–R02, V01–V05). Counts group requirements; they are not a readiness percentage.

Supplementary [Trace-QEMU.csv](Trace-QEMU.csv) records 16 `QEMU-DEV` emulator-development checks (QEMU-01..QEMU-16) for the cooperative LEON3/QEMU development boot in QEMU `leon3_generic` (ADR-0008). They are outside this normative register and close no requirement here; all 38 OPEN rows, including K10–K13, J02–J03, H04 and B01, remain OPEN.

## 2. State and verification conventions

| Field / state | Meaning |
|---|---|
| `HOST` | An allocated simulation behaviour with an executable check in the host CTest suite. It does not establish target, timing or hardware correctness. |
| `OPEN` | Required future capability or qualification exit with no verification credit. The verification column describes planned evidence (`HIL`, `TEST`, `ANALYSIS`, `REVIEW` or a future campaign). |
| `Owner` | Directory responsible for the requirement. Existing placeholder directories mean allocation only, not implementation. |
| `Verification` (HOST) | One or more CTest names that must pass in Debug, Release and sanitized host configurations. |
| `Verification` (OPEN) | Target evidence class and short description; not executed. |
| `QEMU-DEV` (supplementary only) | Emulator-development check in `Trace-QEMU.csv`, scoped to QEMU `leon3_generic` only; not a state in this normative register and confers no target, timing, security or flight credit. |

The host verification results are in [Verification.md](../docs/Verification.md) and the evidence bundle `releases/evidence/2026-12-24-host-macos-arm64/`.

## 3. Scope and system context

R-FOS is the flight-operating-system programme for TN-Scan-1. In the target allocation, R-FOS provides the kernel, time and scheduling services, bounded IPC, memory services, fault detection/isolation support, boot/update trust, command/telemetry authentication, mode supervision and interfaces to dedicated spacecraft functions. Physical output authority is not granted by ordinary tasks or payload descriptors: independent enables, inhibits, cutouts and fencing hardware remain required. The payload data handling unit (PDHU) is a separated domain handling image bytes; only descriptors, credits, health, metadata and bounded control cross into the OBC flight loop.

The current increment implements and checks a **host-simulation kernel subset** plus a separate **emulator-scoped LEON3/QEMU development boot demonstrator** (`ports/leon3/`, cooperative flat-register, uncalibrated emulated GPTimer0, QEMU `leon3_generic` only). It does not implement target boot, a GR740 BSP, physical drivers, persistence, security services, redundancy fencing, mission mode control, ADCS/EPS/thermal/communications flight applications or PDHU/payload software. Those are specified and allocated as OPEN.

### 3.1 Platform assumptions for this increment

- Single caller thread, one simulated processor, unsigned 64-bit logical ticks.
- Static capacities: 32 task slots, 8 priority levels (0 highest, 7 lowest), 16 notification timers, 16 simulated IRQ sources, 16 fault records, 16 combined synchronization objects, caller-owned queues (no global queue-slot limit), 64 pool blocks of 128 bytes.
- Host execution: POSIX threads on macOS/Linux with a single-active-task handshake; Windows fiber adapter retained but **not executed** in this verification. No wall-clock time is read by the kernel; `rf_advance`/`rf_tick` inject logical time.
- The host OS may delay the whole process, and a task that never reaches a kernel boundary cannot be pre-empted. Host measurements are not WCET, ISR latency or deadline evidence.
- No implicit conversion between logical ticks and UTC or physical seconds. Target tick calibration and drift control remain OPEN (K12).
- A separate emulator development boot exists for QEMU `leon3_generic` (cooperative flat-register, emulated GPTimer0 counting, static unguarded stacks). It demonstrates target-compiled kernel logic in emulation only and does not implement or verify the target platform assumptions above or close any requirement in `Trace.csv`.

### 3.2 Assumptions and constraints

- All API calls require valid caller storage and non-overlapping input/output spans where applicable. Public objects (queues) are caller-owned and become invalid for re-initialization while shared.
- A task may hold at most one non-recursive mutex. A mutex holder may not sleep or block on another object. This is a documented capability limit (RF-005), not a target capability claim.
- Interrupts and fault injection are simulated by software calls on the host. No physical interrupt, exception stack, memory partition, MPU/MMU, ECC, cache or DMA behaviour is modelled.
- Storage is a volatile caller-owned 4096-byte array; no persistence, atomic commit or power-loss semantics exist.
- Unknown trust, ownership or capability denies action. Failed operations do not commit rejected data except diagnostic counters, timeout state and fail-safe latches.

## 4. Requirements summary by group

The exact statements are in `Trace.csv`. This section summarises intent and closure state.

### 4.1 Kernel lifecycle, scheduling and time (K01–K13)

- **K01–K06 (HOST):** initialisation/re-initialisation rules, rejected nested scheduler entry, clean shutdown; slot reclamation and stale-handle rejection across resets and reuse; suspend/resume/priority changes; lowest-numeric priority selection with peer rotation at injected ticks/yields; saved local task context and reschedule on injected tick or higher-priority wake; tick accounting to running/idle tasks with per-task runtime and observed maximum slice.
- **K07–K09 (HOST):** checked tick/deadline arithmetic, rejection of unrepresentable time, phase-preserving late periodic releases with skipped-period count; one-shot and periodic notification timers with cancellation; single-shot latch for missed deadline/heartbeat per arming.
- **K10–K13 (OPEN):** physical interrupt pre-emption and register-window/interrupt-state restoration; static guarded task/exception stacks and idle context; calibrated monotonic fine counter/hardware tick; meeting assigned response budgets under DMA/multicore interference.

### 4.2 Memory (M01–M04)

- **M01–M02 (HOST):** 64 aligned 128-byte blocks with exhaustion signalling, high-water stats and stale-token rejection; validation of leading and trailing canaries, requested length and poisoned unused bytes, with quarantine of corrupted allocations. These are diagnostic software guards only.
- **M03–M04 (OPEN):** memory partitions/executable permissions/DMA containment; reporting and isolating corrected/uncorrectable ECC errors.

### 4.3 Inter-task communication and synchronisation (I01–I07)

- **I01–I04, I07 (HOST):** bounded FIFO queues with short-receive head preservation, one-slot mailbox and corruption detection; binary/counting semaphores with finite waits; mutex ownership, priority inheritance, timeout and handoff; sticky notification bits (any/all, consumption, timeout); FIFO service of same-effective-priority waiters by arrival sequence.
- **I05–I06 (OPEN):** shared event groups and blocking queue waits with cancellation; versioned interprocessor messages with sequence checks and finite backpressure.

### 4.4 Interrupt model (J01–J03)

- **J01 (HOST):** simulated IRQ registration, pending ordering by priority then source, no nesting, delivery via notification/task wake.
- **J02–J03 (OPEN):** target interrupt mask/restore and deferred ISR work; exception context isolation/reset on invalid restore.

### 4.5 HAL, storage and drivers (H01–H04)

- **H01 (HOST):** reject out-of-capacity simulated storage ranges including arithmetic wrap.
- **H02–H04 (OPEN):** reviewed drivers where fitted, extended interfaces only where fitted, and frozen board ABI/reset/clock/interrupt/linker inputs from controlled documents.

### 4.6 Fault detection, isolation and recovery (F01–F11)

- **F01 (HOST):** inhibit dispatch after a fatal monitor/fault indication and preserve a bounded chronological fault log with loss count.
- **F02–F03 (OPEN):** independent watchdog supervision without unconditional kicks; persistent reset cause/log/overflow and link timeout retention across reset.
- **F04–F11 (OPEN):** mode sequencing with output inhibits; ADCS sensor validation and bounded controller requests; EPS monitoring/load shedding while independent protection remains active; thermal validation/heater policy; prioritised communications and link timeout; versioned telemetry/command validation against canonical byte vectors; gated payload mode/capture/metadata.

### 4.7 Payload data handling (P01–P04)

All OPEN: descriptor-only isolation of image bytes; reviewed FPGA/DMA acquisition with length/sequence/CRC checks; optional compression/integrity and power-loss-safe persistent storage; product prioritisation, retry and downlink scheduling.

### 4.8 Boot and update trust (B01–B03)

All OPEN: startup initialisation and validated kernel transfer; authentication of primary/recovery images with bounded retries and failure/version records; staged signed updates with atomic anti-rollback commit.

### 4.9 Command/key security (S01–S02)

All OPEN: authenticated role-bound commands with replay/duplicate/window rejection; isolated key handles with provisioning, rotation, revocation and non-secret audit.

### 4.10 Redundant OBC fencing (R01–R02)

All OPEN: single fenced command authority with both inhibited on ambiguous grant; peer configuration/freshness checks before controlled recovery boot.

### 4.11 Standards, test and release evidence (V01–V05)

- **V02 (HOST):** bounded capacity and repeated reset stress with observable failure exit.
- **V01, V03–V05 (OPEN):** tailoring and independent review; HIL latency/switch/execution measurement with traceable uncertainty; long-duration fault coverage/timing margins with witnesses; controlled releases with SBOM, hashes, traceability and independent rebuild/approval.

## 5. External interfaces and unresolved allocations

The logical interfaces, authority boundaries and rejection rules are described in [Interfaces.md](../docs/Interfaces.md), [Mission.md](../docs/Mission.md), [Payload-and-PDHU.md](../docs/Payload-and-PDHU.md), [Redundancy.md](../docs/Redundancy.md) and [Security.md](../docs/Security.md). They are design intent only.

Systems authority must still supply:

- TN-Scan-1 mission phases, mode transitions, deadlines and accepted autonomy limits;
- approved OBC board/revision, GR740 or other processor selection, memory map, clock/reset tree, schematics, fitted interfaces and HIL bench;
- response-time budgets, WCET margin policy, tick calibration and time distribution policy;
- sensor/actuator units, validity ages, safe thermal/power thresholds and independent protection design;
- telemetry/telecommand packet standard, link budget, downlink windows and canonical byte-vector test fixtures;
- payload detector/FPGA/DMA image formats, rates, storage budget and compression policy;
- key custody/provisioning/rotation, threat model, physical trust anchor and authentication algorithms;
- assurance levels, applicable standards tailoring, hazard analysis, verification independence and release approval authority.

Until these inputs are approved, the affected requirements remain OPEN and no timing, availability, security or mission-readiness claim is made.
