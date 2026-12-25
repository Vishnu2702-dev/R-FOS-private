# FDIR and Fault Containment Design

Document 09 · R-FOS 0.2.0-host + dev-leon3-qemu · Host fault latch/monitor model verified; the separate QEMU `leon3_generic` development self-test exercises FDIR monitor/latch logic in emulation only; target watchdog, persistence, containment and recovery OPEN.

## 1. Safety concept and claim boundary

FDIR has two distinct layers:

1. **Host-verified software model:** monitor arming, heartbeat renewal, absolute deadline expiry, simulated fault injection, chronological fault ring with loss count, and latched dispatch inhibition. This demonstrates deterministic kernel bookkeeping on host only.
2. **Target safety layer (OPEN):** independent watchdog, external output inhibits, memory protection/ECC handling, persistent reset/fault logs, reset-cause capture, mode/recovery authority and FDIR for mission subsystems. None is implemented or tested.

Stopping dispatch or latching `k.stats.inhibited` in software is a **test observable**, not a physical safe state. A wedged CPU, corrupted memory, lost clock or faulty output driver cannot be controlled by the host model; independent hardware protection is required.

## 2. Implemented host FDIR mechanisms

### 2.1 Monitors

- `rf_monitor(id, deadline, heartbeat_period)` (dispatcher only) arms either/both checks for a live task. Deadline is absolute logical tick; zero disables. Heartbeat period is relative ticks; zero disables; expiry is set to `now + period` with checked addition. Arms are rejected if `deadline <= now`, period/expiry overflows or a fault is latched.
- `rf_beat()` renews the current task's heartbeat expiry only; requires an armed heartbeat (`RF_STATE` otherwise) and rejects overflow.
- `monitor_check()` runs on each time advance (`rf_advance`/`rf_tick`/task advance path). A task at or beyond its deadline trips `RF_DEADLINE`; at or beyond its heartbeat expiry trips `RF_HEARTBEAT`. Monitors include suspended/sleeping tasks (sleeping silent task models a missed beat).
- Deleting a task or normal task return removes monitoring; no automatic stale-monitor evaluation remains. `rf_delete` detaches timers as well.

### 2.2 Fault latch and chronological record

- `trip(task, cause)` appends `{tick, task_id, cause}` to a 16-entry ring, overwrites oldest when full and increments saturating `lost`, then sets `inhibited = true`. Causes include `RF_DEADLINE`, `RF_HEARTBEAT`, `RF_OWNER_EXIT`, `RF_STACK`, `RF_MEMORY`, `RF_EXCEPTION`.
- `rf_fault(newest, &record)` reads newest-first (`newest=0` latest); out-of-range index returns `RF_EMPTY`.
- A task returning while holding a mutex trips `RF_OWNER_EXIT`.
- `RF_INJECTION` builds expose `rf_inject(cause, id)` for simulated `RF_MEMORY`, `RF_EXCEPTION` or `RF_STACK` faults on a live task; it trips immediately. It is a test-only seam and does **not** represent hardware detection, ECC, stack guard or stack overflow detection.
- Once inhibited: `rf_run` returns `RF_TRIP`; task creation, scheduling calls, synchronisation allocation/use, timer arming, IRQ operations and time advances reject; best-effort reads (metrics, fault log, pool stats, existing-timer cancel/overrun query) and `rf_init`/`rf_shutdown` remain available for evidence capture and teardown/restart. Fault history is in volatile kernel memory and is lost at shutdown. There is no in-place latch clear; capture records before teardown.

### 2.3 Simulated interrupt/fault interaction

Interrupts are raised by software and serviced explicitly; unserviced or withheld interrupt notification leads to heartbeat expiry at the logical tick boundary in the `loss` scenario. This models a missed deadline sequence on host clock, not physical interrupt loss, spurious vectors or nested faults. `interrupts` tests pending ordering, duplicate raise and stale binding.

## 3. Evidence and limits

- Verified host tests: `faults`, `loss`, `interrupts`, `boundaries`, `stress`, plus `campaign` scenario; all pass in Debug, Release and ASan/UBSan sanitized builds.
- Separate emulator-development evidence: the LEON3/QEMU 12-phase boot self-test (`ports/leon3/selftest.c`, ADR-0008) exercises host-equivalent FDIR heartbeat/deadline/injection logic and fault-record loss accounting (`lost=48`) on QEMU `leon3_generic`; it remains software-level and emulator-only and adds no watchdog/persistence/hardware-credit claim (QEMU-DEV trace only).
- `faults` exercises simulated injection, fault ring saturation/read order, inhibition and required teardown/re-init behavior.
- `loss` withholds simulated interrupt releases after eight completions; expected successful test exit requires heartbeat expiry and latch at logical tick 10; any deviation exits non-zero.
- **Not verified:** real watchdog expiry, wedged processor detection, power-cycle reset cause persistence, fault log retention across reset, ECC corrected/uncorrectable error handling, memory containment, stack overflow detection, actuator inhibit readback, recovery policy/transition matrix, long-duration fault coverage. The QEMU development self-test is cooperative emulation only and does not verify any of these. These map to OPEN requirements F02–F11, M03–M04, J02–J03, V04.

## 4. Target FDIR architecture (proposed, OPEN)

### 4.1 Monitor and reset authority

- Critical task heartbeats are supervised by a hardware watchdog in an independent clock/power domain, with no unconditional kick path in software. A dedicated supervisor pattern or hardware window watchdog must require evidence of healthy scheduling, not merely any task execution (F02).
- Output enables for hazardous functions (heaters, payload power, actuators, RF) are gated by hardware interlock/inhibit lines independent of the OBC; software requests cannot override independent EPS/thermal cutouts or emergency inhibit (F04, F07, F08).
- Reset cause and a persistent fault record are committed before any controlled restart; overflow is recorded and not silently lost. Link timeout, watchdog cause and update state survive reset (F03, B03).
- Recovery: validate reset cause, configuration, health, authority epoch and checkpoint freshness before nominal/recovery actions. Never resume a partially issued capture without reconciling hardware state; never issue non-idempotent action after ambiguity without readback/operator decision (R02, P03).

### 4.2 Mode and fault policy skeleton (to be approved by mission authority)

| State | Entry conditions | Outputs | Exit / recovery |
|---|---|---|---|
| Startup / self-test | Reset, boot verified | Payload/actuator inhibits asserted | Health pass + authority → Safe; failure → remain Safe/Inhibit |
| Safe / Inhibit | Boot, fault, ambiguity, stale peer | Hazardous loads inhibited; housekeeping available | Fresh health + approved command + authority → Nominal/Low-power |
| Nominal | Health gates passed, current authority, explicit release | Managed loads only within limits | Fault/timeout/load shed → Safe/Low-power/Emergency |
| Low-power | Power/thermal constraint or mission schedule | Discretionary loads shed | Power recovery + approval → Safe/Nominal |
| Emergency | Critical fault, power/thermal trip, watchdog | Independent hardware inhibits; minimal survival | Only approved recovery/reset path; no automatic resume |
| Recovery | Controlled reset/re-init/peer recovery | Inhibits asserted until checks pass | Verified config/health/fresh checkpoint → Safe |

Transition conditions, thresholds, timers and autonomy limits require mission and hazard analysis; this table is architecture intent, not implemented logic (F04 OPEN).

### 4.3 Fault containment layers (to implement and verify)

1. **Temporal:** fixed-priority pre-emptive scheduler with reviewed WCET/blocking analysis and watchdog independent supervision.
2. **Spatial:** MPU/MMU partitions, non-executable data where supported, stack guards and high-water measurement, DMA ownership containment (M03–M04).
3. **Data:** end-to-end CRC/integrity on descriptors/storage/telemetry, sequence/epoch checks, quarantine of corrupted pool blocks (pool host behavior is diagnostic only).
4. **Authority:** fenced OBC grant, mutually exclusive enables, hardware readback, inhibited on split-brain or stale epoch (R01–R02).
5. **Energy/thermal/power:** independent EPS cutouts and hardware thermal protection remain authoritative over software requests (F07–F08).

## 5. Verification requirements before target FDIR credit

- Host regression for every implemented software FDIR state/transition (already required for HOST rows only).
- Target HIL injection: corrected/uncorrectable ECC, missed tick, stuck CPU/watchdog expiry, invalid restore/trap, stack guard, DMA fault, bus saturation, power interruption during commit, split-brain grant, stale peer, sensor/link failure, payload abort per mode (F03–F11, M04, V03–V04).
- External time reference and witness traces with calibrated uncertainty; response-time and recovery-time margins; independent review of raw traces.
- No FDIR credit is claimed from host tests. Root causes in `registers/defects.csv` and open risks in `registers/risks.csv` remain tracked until closed with target evidence.
