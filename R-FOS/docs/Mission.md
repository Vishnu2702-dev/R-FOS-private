# TN-Scan-1 Mission Flight Software Architecture

Document 12 · R-FOS 0.2.0-host · Status: **allocation and design intent only**; no mission flight application is implemented or verified.

## 1. Mission context and document boundary

TN-Scan-1 is an Earth-observation mission concept with PAN, multispectral and NIR imaging payloads, a payload data handling unit (PDHU), ADCS, EPS, thermal control, communications and redundant OBCs. This document describes how R-FOS is intended to host flight functions and where authority boundaries sit. It does not replace mission systems engineering, ICDs, hazard analysis or certified safe limits. Mission parameters, orbits, data rates, storage/downlink budgets, sensor/actuator specifications, power/thermal limits and communications standards are unavailable (HW-008–HW-012; RSK-010). Requirements F04–F11 remain OPEN.

## 2. Authority model

| Function | Authority / constraint | Current state |
|---|---|---|
| Mode/supervisor | R-FOS supervisor sequences startup/health gates, modes, bounded requests; cannot override independent hardware inhibits | Not implemented (F04) |
| ADCS | Dedicated controller owns deterministic attitude loop/wheel/magnetorquer actuation; OBC validates sensor data and sends bounded requests only | Not implemented (F05–F06) |
| EPS | Independent hardware cutouts/protection own battery and bus safety; OBC monitors and requests load shedding within approved limits | Not implemented (F07) |
| Thermal | Independent hardware protection/approved safe policy owns heater authority; OBC validates sensors and requests heat within limits | Not implemented (F08) |
| Communications | OBC supervises link timeout, prioritises command/housekeeping over payload; radio/modem handles link layer per ICD | Not implemented (F09–F10) |
| Payload | OBC issues requests with permits/readiness gates; detector/payload controller executes; PDHU owns image bytes | Not implemented (F11, P01–P04) |
| PDHU | Independent domain acquires via FPGA/DMA, stores and downlinks image products; OBC sees descriptors/credits/health only | Not implemented (P01–P04) |
| Boot trust | Immutable verifier selects authenticated images and enforces version floor; ordinary tasks cannot select image | Not implemented (B01–B03) |
| Redundancy | External arbiter owns mutually exclusive OBC enable and persistent epoch; boot grants neither; ambiguous state inhibits both | Not implemented (R01–R02) |

## 3. Mode architecture (design intent, requiring mission approval)

```text
Reset -> Boot verify -> Startup self-test -> SAFE (inhibited)
                                   | health + authority + release
                                   v
                            NOMINAL -------- schedule/constraint ----> LOW_POWER
                               |  \                                         |
                 fault/link loss \  \--- approved recovery -------------> SAFE
                                  v
                            RECOVERY / SAFE ---- critical fault ---> EMERGENCY (HW inhibits)
```

| Mode | Entry gates | Permitted activity | Outputs / inhibits | Exit |
|---|---|---|---|---|
| Boot/Startup | Reset, verified boot image | Minimal housekeeping, watchdogs, self-test, configuration/health check | Payload/actuator/RF inhibits asserted; boot grants no redundancy authority | Pass + fresh health + authority → SAFE; fail → SAFE/Emergency |
| SAFE | Boot failure, fault, stale peer/authority, operator command | Housekeeping, fault log, recovery preparation | Hazardous loads/payload/heater/actuators inhibited except approved survival functions | Explicit release after gates |
| NOMINAL | Fresh health, current authority, explicit release, approved config | Normal imaging, ADCS requests, telemetry/downlink scheduling, load management | Within approved limits; independent protections remain active | Fault/schedule/power/mission command → SAFE/LOW_POWER |
| LOW_POWER | Power/thermal constraint or schedule | Shed discretionary loads; essential housekeeping; limited comms | Payload/heater/actuator loads restricted per approved policy | Power/thermal recovery + approval → SAFE/NOMINAL |
| RECOVERY | Controlled reset/peer recovery/watchdog event | Validate config/checkpoint/freshness; reconcile hardware state; no capture resume until reconciled | Inhibits remain until validation complete; no replay of pending non-idempotent commands | Validated → SAFE; failure → remain SAFE/Emergency |
| EMERGENCY | Critical power/thermal/fault, independent trip | Minimal survival; log; wait for approved recovery | Independent hardware inhibits dominate software | Approved recovery/reset procedure only; no automatic safe→nominal without checks |

Thresholds, timers, load-shedding order, heater limits and autonomy on link loss must be supplied/approved by mission/thermal/power authority. No safety thresholds are invented here.

## 4. Supervisor and mission services design

### 4.1 Supervisor (F04)

- Consumes time-tagged health records from kernel/FDIR, EPS, thermal, ADCS, comms, payload and PDHU; validates freshness/validity and bounds before use.
- Maintains mode state with explicit transition guards, inhibits and release conditions; commands to outputs pass independent enable/interlock and redundancy authority.
- Supervises startup self-test, watchdog servicing (no unconditional kicks), load shedding, recovery sequencing, payload start/abort and downlink scheduling.
- Records mode transitions, rejects, faults and operator commands in a persistent, tamper-evident journal (target hardware OPEN). No implementation exists; host kernel has no mode state machine.

### 4.2 ADCS interface (F05–F06)

- Inputs: star tracker, IMU, sun sensor, magnetometer, GNSS; each with sensor ID, sequence, acquisition time, validity, calibration ID and units to be frozen in ICD. Reject stale/invalid/inconsistent/non-finite samples; do not propagate stale attitude into control.
- Outputs: bounded requests to a dedicated ADCS controller (e.g., wheel torque/momentum requests, magnetorquer commands) through a reviewed command/ack protocol with limits, expiry and completion status. The OBC does not directly drive actuators or close the fast attitude loop.
- Fault handling: controller loss, missed response, invalid mode request or over-limit request → safe/standby per ADCS ICD; independent controller failsafe retains authority.

### 4.3 EPS interface (F07)

- Inputs: battery charge/voltage/current, bus voltages, temperatures as needed, switch/load states, hardware trip bits; each time-tagged/validated. Unknown/stale readings never enable a load.
- Outputs: load-shedding and charge-management **requests** within approved limits; independent EPS protection/cutouts remain active and authoritative. Low-power entry on power/thermal constraints; recovery requires validated power state and approval.
- Unknown: battery chemistry/limits, load priority table, bus architecture, protection thresholds (HW-009).

### 4.4 Thermal interface (F08)

- Inputs: validated temperature channels/time/validity; open/short/stale detection.
- Outputs: bounded heater requests subject to independently protected safe policy and inhibits; cannot enable heater on invalid reading or in inhibit state.
- Unknown: heater zones/authority, safe temperature bands, sensor placement/redundancy (HW-010).

### 4.5 Communications (F09–F10)

- Incoming command/telemetry path validates framing, identity, epoch, sequence, role, bounds and authenticator before action; commands above payload housekeeping in scheduling/bandwidth; link timeout triggers approved autonomy/link-loss policy.
- Telemetry/command encoding uses versioned canonical byte vectors (no native structs); validation against cross-language reference vectors is OPEN F10.
- Saturation handling: reserve memory/scheduling/transport capacity for command and housekeeping above PDHU/bulk payload; supervise link timeout and downlink windows.
- Unknown: RF band/modulation/data rate, CCSDS/profile, encryption/authentication standard, ground interface (HW-011).

### 4.6 Payload operations (F11)

- Payload requests are gated by mode, thermal/power permits, storage/readiness, PDHU credits and conflict rules; capture can be aborted per mode; metadata (time, mode, band set, exposure, calibration/health) accompanies product descriptors.
- Three modes: PAN, multispectral, NIR; mode-specific init/exposure/readout/health sequencing requires detector/FPGA ICD. No mode implementation exists.
- PDHU isolation: images flow detector → FPGA → PDHU → storage/downlink; OBC exchanges descriptors, credits, health, time and commands only (see [Payload-and-PDHU.md](Payload-and-PDHU.md)).

## 5. Task and timing allocation concept (not yet schedulable)

When target timing budgets exist, task partitioning should reserve capacity for safety-critical control/housekeeping independent of payload pressure, use bounded operations and static allocation, and be analysed for blocking/interference. Candidate task classes: supervisor/health, command/telemetry, FDIR/watchdog service, storage/journal, payload control, PDHU descriptor service, comms scheduler. No priority assignment, period, WCET or stack budget is defined. Host simulation task model is not a scheduling design for flight.

## 6. Security and redundancy integration

- Boot trust/update and command/key management are in [Security.md](Security.md); all are OPEN.
- Warm-standby OBC arbitration, epoch, checkpoint freshness and fencing are in [Redundancy.md](Redundancy.md); all OPEN.
- Physical inhibits and independent protection are mandatory; software mode logic must never be the sole barrier to hazardous outputs.

## 7. Open inputs and planned evidence

Open mission inputs: system hazard analysis, mode/load-shedding/heater/attitude limits, ICDs for all subsystems, orbit/power/thermal environment, downlink/storage budgets, sensor/actuator/controller specs, security policy/keys and HIL bench. Planned evidence: approved mode transition matrix tests, stale/invalid sensor tests, load-shed/brownout tests, heater limit/open-circuit tests, link-saturation/timeout tests, payload mode/abort tests, canonical command/telemetry vectors, HIL with actuators disconnected and hardware protection verified. None is executed in this increment; all F04–F11 requirements remain OPEN.
