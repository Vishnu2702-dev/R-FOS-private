# Software and System Architecture Description

Document 06 · R-FOS 0.2.0-host + dev-leon3-qemu · Status: host kernel architecture verified in simulation; separate LEON3/QEMU cooperative development boot demonstrator verified in QEMU `leon3_generic` only; GR740 target and mission layers allocated/design-only.

## 1. Architectural status and evidence boundary

Two executable, evidenced architectures exist. The **host-simulation kernel** is built from `configs/core.cmake`, `hal/host.c` and `ports/host/posix.c` (or the unverified Windows port) and runs as a single-active-task simulation with injected logical time. The second is a separate **LEON3/QEMU development boot demonstrator** under `ports/leon3/` (ADR-0008), built freestanding for QEMU `leon3_generic` with a cooperative flat-register context switch, trap table, emulated GPTimer0 interrupt counter and polled UART. It executes the target-compiled kernel logic on the emulator only; it is cooperative, uncalibrated and QEMU-model-specific, cannot pre-empt arbitrary code and does not establish GR740/LEON4 hardware behaviour. Neither is a spacecraft image.

The target architecture (GR740/LEON4 candidate, boot trust, FDIR, mission services, PDHU, redundant OBC) is specified as a proposed allocation. No code in `bootloader/`, `security/`, `flight/`, `pdhu/`, `drivers/` or a physical target HAL exists beyond README placeholders; `ports/gr740/` draft assembly is not linked or executable and `ports/leon3/` is emulator-scoped only. Requirements remain OPEN as recorded in [Trace.csv](../requirements/Trace.csv); supplementary emulator checks are in [Trace-QEMU.csv](../requirements/Trace-QEMU.csv).

## 2. Host-verified kernel decomposition

```text
                 +-------------------------------------------+
                 |             Application tasks             |
                 |  (tests / campaign; caller-owned objects) |
                 +--------------------+----------------------+
                                      | rf_* API (C11)
       +------------------------------+-------------------------------+
       |                              |                               |
+------v-------+             +--------v--------+              +-------v-------+
| kernel/core  |             | kernel/sync     |              | kernel/queue  |
| tasks, pick, |<------------| sem/mutex, wait |              | bounded FIFO  |
| time, run    |             | fairness, PI    |              | caller memory |
+------+-------+             +--------+--------+              +-------+-------+
       |                              |                               |
+------v-------+             +--------v--------+              +-------v-------+
| kernel/time  |             | kernel/signal   |              | memory/pool   |
| timers, due, |             | flags/notify,   |              | guarded static|
| advance      |             | wait_seq        |              | blocks        |
+------+-------+             +--------+--------+              +-------+-------+
       |                              |                               |
       +------------------------------+-------------------------------+
                                      |
       +------------------------------+-------------------------------+
       |                              |                               |
+------v-------+             +--------v--------+              +-------v-------+
| fdir/monitor |             | hal/host.c      |              | ports/host    |
| monitor_     |             | volatile store, |              | posix.c (host |
| check, trip, |             | simulated IRQs  |              | verified) /   |
| fault log    |             |                 |              | windows.c     |
+--------------+             +-----------------+              +---------------+
```

Key invariants implemented in the host kernel:

- **Single owner at a time.** The POSIX port uses one thread per simulated task but the dispatcher grants execution to exactly one thread; a task parks at kernel call boundaries (`park` → `port_leave`). The Windows port uses fibers and is not verified here. Only the dispatcher calls `rf_run`; tasks cannot re-enter dispatch.
- **Logical time only.** `kernel/core.c`, `kernel/time.c`, `fdir/monitor.c` and all IPC operate on `uint64_t` ticks. Wall clock is used only by the host campaign (`simulation/campaign.c`) for observational timestamps, never by kernel logic.
- **Static bounded state.** All kernel, timer, IRQ, resource, pool and fault records are statically allocated; scans are bounded by fixed capacities. Static iteration counts are not a target execution-time bound.
- **Explicit status returns.** The 15-value `rf_status` enum separates success (`RF_OK`) from 14 failure codes; rejected operations generally leave state unchanged except monitored timeout, fail-safe latches and diagnostic counters.
- **Injected context.** Task identity is derived from the currently running slot (`k.current`); handles are monotonic 64-bit `rf_id` values from a process-lifetime sequence that is retained across re-initialisation, and stale handles are rejected because deleted task slots are cleared.

## 3. Host host-port architecture (ADR-0002)

`ports/host/posix.c` creates one OS thread per task slot on first creation. Task threads start parked and alternate with the dispatcher through a shared mutex and per-slot/dispatcher condition variables. Stack size is requested as 1 MiB per simulated task; this is a host resource, not a spacecraft stack budget.

Consequences and limits, confirmed by test and source review:

- Saved stack-local variables survive suspend/block/resume as tests demonstrate.
- A CPU-bound task that does not call a kernel boundary cannot be pre-empted; CTest per-test timeout is 30 seconds.
- Host thread scheduling and OS load affect wall-clock timings reported by `campaign`, which are **not** used as real-time evidence.
- Deletion/shutdown joins task threads. Teardown failure is reported; abnormal host thread termination is not a modelled target exception.
- Kernel scheduling choices remain deterministic because only one simulated task runs at a time between explicit park points.

### 3.1 LEON3/QEMU development boot architecture (emulator scope only)

Under ADR-0008, `ports/leon3/` adds a freestanding SPARC V8 development port compiled from the same core source list as the host build plus `hal/host.c` (simulated storage/logical IRQ HAL semantics are still used for those HAL calls):

- `startup.S` enters at `0x40000000` in flat-register mode (`-mflat`, CWP=0, WIM=0), installs a 4 KiB-aligned 256-entry trap table at `0x4000a000`, clears BSS and enters the scheduler stack.
- `traps.S` implements the trap table/wrapper, saves incoming window/PSR/TPC/TNPC/TT/ICC state on a dedicated 8 KiB IRQ stack, dispatches emulated GPTimer0 IRQ6 (`TT 0x16`) and `TA 0` (`TT 0x80`), restores ICC and returns. Unexpected traps halt and report.
- `context.S` performs a cooperative flat-register switch of callee-saved registers, SP and resume PC only; the scheduler and 32 task contexts use static unguarded stacks (16 KiB scheduler, 8 KiB IRQ, 8 KiB per task).
- `bsp.c`/`console.c` use QEMU `leon3_generic` addresses (RAM `0x40000000`, UART `0x80000100`, IRQMP `0x80000200`, GPTimer `0x80000300`), start GPTimer0 at scaler 39/reload 999 (nominal ~1 ms, uncalibrated), poll UART output and count GPTimer interrupts.
- The boot loop/self-test remain cooperative: the GPTimer ISR increments a counter and reloads the timer, and the loop advances kernel time explicitly (`rf_advance(1)` per observed tick). There is no scheduler-tick ISR, pre-emption, window spill/fill, FPU state, nested IRQ, MMU/MPU, cache/DMA/ECC, persistence, watchdog or secure boot.

This architecture is QEMU-model-specific and must not be copied into a GR740 BSP. It contributes no normative target requirement closure; `requirements/Trace-QEMU.csv` records the 16 emulator development checks.

## 4. Scheduling and time architecture

- Priorities are 0 (highest) through 7 (lowest). `pick()` scans priority levels, then task slots starting at a rotating per-level cursor; first ready task at the lowest numeric priority runs. Equal-priority ready tasks rotate when dispatched.
- `rf_tick` and `rf_sleep` charge logical time via `advance()`; `rf_advance` advances idle/dispatcher time and rejects overflow or task context. `rf_yield` rotates without time charge.
- Per-task runtime, dispatch count, observed maximum slice and global busy/idle/switch counters are retained; `max_slice` is bounded by one simulated tick here.
- `sleep`/waits set an absolute `wake` tick after checked addition. Timeout at equality wins over timer bits delivered at the same tick.
- Timer `due`/`period` arithmetic rejects delay/period overflow at arm time and saturates late `missed` count instead of wrapping (RF-004; boundary test gap open). Late periodic timers preserve original phase and auto-retire when no next expiry is representable.

Target scheduling (pre-emptive tick/IRQ, context switch, static stacks, window/FPU save, multicore/DMA interference) is designed in [Ports-and-BSP.md](Ports-and-BSP.md) and [Kernel-and-API.md](Kernel-and-API.md), and remains OPEN (K10–K13, J02–J03).

## 5. Memory and communication architecture

- **Pool:** 64 fixed blocks of 128 bytes, aligned to `max_align_t`; each block holds a leading mark, requested size, data, trailing mark and quarantine/id state. `rf_validate`/`rf_release` detect canary or poisoned-tail corruption and quarantine the block. This is not memory protection, ECC or partition enforcement (M03–M04 OPEN).
- **Queues:** caller-owned `rf_queue` with capacity 1–32, payload 1–128 bytes, copy semantics; short receive returns `RF_RANGE` without dequeuing; malformed stored length yields `RF_CORRUPT`; no blocking queue wait (I05 OPEN).
- **Synchronisation:** 16 combined static resource slots for counting/binary semaphores and one non-recursive mutex per task; priority inheritance is direct one-hop donation to the mutex owner; `best_waiter` selects by `(effective priority, wait_seq)` so equal-effective-priority waiters are FIFO by arrival. There is no multi-lock nesting, deadlock detection or ceiling protocol (RF-005, I05–I06 OPEN).
- **Notifications:** 32 sticky bits per task; any/all match, consumption on return, timeout; used by timers and simulated IRQ delivery.
- **SIM HAL:** `rf_store` is a volatile caller-owned 4096-byte RAM model with overflow-safe bounds checks; `rf_irq_*` models pending source priority and masks in RAM. There is no hardware interrupt controller, persistence, atomic commit, DMA, ECC or timer/clock device.

## 6. Fault detection and fail-safe host model

`fdir/monitor.c` implements `rf_monitor` (absolute deadline, relative heartbeat period), `rf_beat`, `rf_inject` (fault-injection build only, simulated causes), chronological fault ring with overwrite loss count, and latch of `k.stats.inhibited`. Once inhibited, `rf_run` returns `RF_TRIP` and most mutating kernel calls reject; read-only snapshots, `rf_fault`, `rf_read`/`rf_write` simulation helpers and teardown remain available for evidence capture. There is no in-place latch clear; shutdown and re-init are required after recording the fault log. The host latch is a test observable only; target output inhibition must occur in an independent fault domain, not by stopping software.

## 7. Target architecture allocation (design only)

### 7.1 Processing domains

1. **Immutable startup and verifier:** reset cause, image selection, version floor, authenticated primary/recovery images; no ordinary task selects an image. (B01–B03 OPEN.)
2. **Kernel and BSP:** one reviewed core initially; task table, clock, timers, IRQ/trap entry, context switch, stacks, cache/FPU/window handling, optional memory partitions. Other cores require a reviewed hold/partition mechanism; no implicit SMP sharing. (K10–K13, J02–J03, M03–M04, H04 OPEN.)
3. **Supervisor and mission services:** time-tagged health, mode transitions, bounded intents for ADCS/EPS/thermal/comms/payload; hardware grant and independent interlocks gate physical outputs. (F04–F11 OPEN.)
4. **Separated PDHU/payload domain:** image bytes never enter the OBC flight loop; descriptor/credit/health/control interfaces only. (P01–P04 OPEN.)
5. **Redundant OBC pair (proposed warm standby):** external arbiter owns mutually exclusive enable lines and persistent monotonic epoch; boot grants neither; ambiguous state inhibits both. (R01–R02 OPEN.)

### 7.2 Boot and authority flow (target design)

Reset → immutable boot/self-test → safe/inhibited state → health gates and current authority/epoch → nominal only after explicit release. Failure, stale peer/checkpoint, missing readback, inconsistent configuration or exhausted epoch keeps outputs inhibited. Emergency and low-power functions may shed loads or inhibit hazardous outputs independently of software. No automatic switchback. Details are in [Security.md](Security.md), [Redundancy.md](Redundancy.md), [Mission.md](Mission.md) and [Payload-and-PDHU.md](Payload-and-PDHU.md).

## 8. Open architectural gaps

The architectural blockers are: (a) no pre-emptive target BSP or approved GR740 hardware data (the `ports/leon3/` demonstrator is emulator-only, cooperative and uncalibrated); (b) no persistent storage, hardware watchdog or independent inhibit; (c) no boot trust/update or command authentication/key services; (d) no mission flight functions, PDHU/payload domain or redundancy arbitration; (e) no hardware timing, HIL or independent verification. Each maps to OPEN requirements and risks RSK-001/002/007/008/010/015 in `registers/risks.csv`.
