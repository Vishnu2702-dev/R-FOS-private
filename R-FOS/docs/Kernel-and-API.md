# Kernel, Scheduler and API Design — R-FOS 0.2.0-host

Document 07 · Status: implementation-matched design description for the host-verified kernel; target behaviour remains OPEN. The same controlled C source is also compiled freestanding and exercised in emulation by the separate `dev-leon3-qemu` cooperative flat-register port (ADR-0008); that emulator-only demonstrator adds no normative requirement closure or target/pre-emption claim.

Public declarations are in `include/rfos.h`, `include/rf_ipc.h`, `include/rf_pool.h` and `include/rf_hal.h`; private kernel state is in `kernel/private.h` and must not be included by clients. Include only the header for the subsystem used. All calls require one host/dispatcher context (no concurrent API entry, real ISR, OS callback, C++ exception or longjmp). Caller storage must be valid and non-overlapping.

## 1. Kernel state and limits

| Item | Host capacity / policy |
|---|---|
| Tasks | 32 slots; priorities 0 (highest) to 7 (lowest); `rf_id` 64-bit monotonic process-wide sequence, zero reserved invalid |
| Timers | 16 slots; relative arm delay > 0; periodic period > 0 or 0 for one-shot |
| IRQ lines | 16 simulated sources, priorities 0–7, 32-bit notification mask |
| Fault log | 16 records, newest at index 0, overwrite increments `lost` |
| Sync objects | 16 combined semaphore/mutex slots |
| Queues | Caller-owned, depth 1–32, payload 1–128 bytes |
| Pool | 64 blocks × 128 bytes, aligned to `max_align_t` |
| Storage | Caller-owned 4096-byte volatile byte array |

All operations return `rf_status`: `RF_OK`, `RF_INVALID` (bad arguments), `RF_STATE` (wrong context/transition), `RF_FULL` (capacity), `RF_EMPTY`, `RF_STALE` (unknown/retired ID), `RF_RANGE` (size/arithmetic), `RF_BUSY` (held/pending), `RF_TIMEOUT`, `RF_OWNER` (wrong unlocker), `RF_LIMIT` (budget consumed), `RF_IDLE` (nothing ready), `RF_TRIP` (latched fault), `RF_CORRUPT` (integrity), `RF_UNSUPPORTED` (reserved). Check every status.

## 2. Lifecycle and task management

- `rf_init()`: dispatcher context only. Rejects double init, initialises the host port context and clears kernel state; static ID sequence is retained so old IDs do not alias after reset. Initialises timers, IRQs, sync objects and pool.
- `rf_shutdown()`: dispatcher only; refuses while any task is running (`k.current`). Deletes all port tasks/joins threads, resets pool, releases port. A failure to release the port returns `RF_STATE`.
- `rf_create(priority, entry, arg, &id)`: dispatcher only, rejects while a task is current or fault is latched. Valid priority `0..7`, non-null entry/out, free task slot and successful host context creation. New task is `RF_READY`; the host task thread/context is created immediately.
- `rf_delete(id)`: dispatcher only, rejects unknown/stale IDs, held mutex owners (`RF_BUSY`), latched fault or current task. Detaches timers for the task, deletes its host context, clears slot (stale handle). Recomputes inheritance.
- `rf_suspend(id)`: only a ready task not holding a mutex; becomes `RF_SUSPENDED`. `rf_resume(id)`: only suspended; ready and reschedules if higher priority than current.
- `rf_priority(id, priority)`: base priority change, recomputes effective priority/inheritance and reschedules if needed.
- `rf_get(id, &info)`: snapshot; `rf_self()` (zero in dispatcher); `rf_metrics()` returns global stats.
- Task return retires the task; returning while holding a mutex trips `RF_OWNER_EXIT`. Unknown/stale handles reject.

Reference tests: `lifecycle`, `dispatch`, `inheritance`, `stress`.

## 3. Scheduling and runtime accounting

- `rf_run(budget)`: dispatcher only; rejects while task current. If inhibited returns `RF_TRIP`. Performs at most `budget` dispatches (zero budget returns `RF_LIMIT`). Selection scans priority 0..7; within the lowest numeric priority with a ready task, scans slots starting at a rotating per-level cursor, advancing the cursor past the selected task. No ready task → `RF_IDLE`. Task stop retires slot. After each dispatch, charge elapsed ticks to running task, update `max_slice`, then if fault latched return `RF_TRIP`; otherwise continue.
- `rf_yield()`: task only; parks ready, rotating peers at same priority without tick charge.
- `rf_tick()`: task only; charges one logical tick then parks ready (or stopped on trip).
- `rf_sleep(duration)`: task only; positive finite duration checked against `now + duration <= UINT64_MAX`; rejects while holding mutex or on overflow (`RF_RANGE`); blocks until wake tick reached.
- `rf_advance(delta)`: dispatcher only; positive idle delta checked for overflow; wakes sleepers/waiters whose absolute wake ≤ now (timeout result for waits), recomputes, fires due timers, runs monitors. Advancing with work ready is an explicit test perturbation; no task executes implicitly.
- Accounting: `now`, `busy`, `idle`, `switches`, `lost`, `inhibited`; per-task `ticks`, `dispatches`, `max_slice`. Counters saturate except tick time which rejects overflow.

Higher-priority ready wake causes immediate reschedule at next dispatch boundary of current task or on preempting call (`rf_notify`/`rf_give`/`rf_resume`/`rf_priority` as applicable); fixed priority may starve lower levels. No deadline scheduling or WCET analysis exists.

## 4. Synchronisation and wait ordering (ADR-0005)

- **Semaphores:** `rf_sem(initial, maximum, &id)` allocates from dispatcher; `0 <= initial <= maximum`, `maximum > 0`. `rf_take(id, timeout)` requires task context; decrements if count > 0, else waits (timeout must be > 0; otherwise immediate `RF_BUSY`). `rf_give(id)` from task or dispatcher hands token directly to the best waiter, consuming the token even if that waiter is later deleted; if no waiter and count < maximum increments; at maximum returns `RF_FULL`.
- **Mutexes:** `rf_mutex(&id)` allocates; `rf_lock(id, timeout)` requires task context (`k.current` required), non-recursive, one held mutex per task, rejects holding another (`RF_STATE`). If owned, waits with timeout (0 → `RF_BUSY`; timeout must be representable). `rf_unlock(id)` requires current owner (`RF_OWNER` otherwise); clears held state, directly hands ownership and wake to best waiter, recomputes inheritance and reschedules. Owner exit while held trips.
- **Wait selection (`best_waiter`):** among tasks waiting on the same object type/object, select lowest numeric `effective` priority; ties break on smallest `wait_seq`, a monotonically incrementing sequence assigned when the wait begins. This fixes the baseline slot-order unfairness (RF-002) and is verified by `fairness` (fails on baseline, passes on 0.2.0).
- **Priority inheritance:** direct one-hop only: a mutex waiter's base priority raises its owner's effective priority while waiting; recomputed on state changes. No nested chains (single held mutex rule), no ceiling protocol or deadlock detection.
- **Notifications:** 32 sticky bits per task; `rf_notify(id, flags)` ORs bits; `rf_wait(mask, all, timeout, &out)` checks match (any vs all); if unmatched and timeout 0 → `RF_EMPTY`; else waits; on success consumes matched bits and writes `out`. Timeout at equality with delivery returns `RF_TIMEOUT`. While holding a mutex, only immediate match is allowed; blocking wait returns `RF_STATE`. Flags wait also assigns `wait_seq` for ordering consistency.

Limits: no shared event groups, blocking queue waits, multi-mutex nesting, recursive mutex, transitive PI or cancellation (RF-005; I05–I06 OPEN). Reference tests: `synchronization`, `inheritance`, `signals`, `fairness`, `boundaries`.

## 5. Timers

`rf_timer(destination, flags, delay, period, &id)` arms a notification timer for a live task; delay > 0, flags non-zero, out non-null, `now + delay` representable. Period 0 = one-shot; positive period = periodic. `rf_cancel(id)` clears active slot (pending bits remain). `rf_overruns(id, &missed)` reads skipped periods.

On `advance`, due timers are processed after state wake/timeout updates:
- Delivery ORs flags into destination task (or drops if destination gone).
- One-shot or missing destination retires.
- Periodic timer computes `late = now - due`, `skipped = late / period`, next delta `period - late % period`; if `now + delta` overflows, retire. `missed` adds `skipped` with **saturation at `UINT64_MAX`** (RF-004). Phase relative to original arming is preserved (late releases coalesce; no burst).

Timer detach on task deletion; timer slot ID is monotonic handle; stale IDs reject. Reference tests: `timers`, `boundaries`, `lifecycle`, plus `stress` timer capacity. Dedicated near-`UINT64_MAX` saturation test is an OPEN test gap (public advance cannot readily force cumulative missed overflow); RF-004 is inspection-verified.

## 6. Interrupt simulation (HOST HAL)

`rf_irq_bind(source, priority, id, mask)` (dispatcher only) binds one of 16 simulated lines to a live task and notification mask; rebinding a non-pending line replaces its previous binding. It rejects pending line (`RF_BUSY`), invalid source/priority/mask (`RF_INVALID`) and unknown task (`RF_STALE`). `rf_irq_raise(source)` marks pending from task or dispatcher context (software call; no pre-emption, no nesting). `rf_irq_service(&source)` selects highest priority pending line (tie lowest source index), clears pending, and notifies the bound task/mask; returns `RF_EMPTY` if none. There is no real ISR stack, masking/restoration or deferred work queue (J02–J03 OPEN; K10 OPEN). Reference tests: `interrupts`, `campaign`, `loss`.

## 7. FDIR monitor and fault latch

- `rf_monitor(id, deadline, heartbeat_period)` (dispatcher only): arms absolute deadline (0 disables) and relative heartbeat expiry from now (period 0 disables). Rejects deadline ≤ now or `now + period` overflow (`RF_RANGE`). `rf_beat()` renews the current task's heartbeat expiry with checked addition; requires active heartbeat. Both checks run on advance; at or beyond limit trips (finish before boundary). Task deletion or normal stop removes monitor state.
- `trip()` records `(tick, task_id, cause)` in 16-entry ring, increments `lost` on overwrite, and latches `k.stats.inhibited = true`. Causes: `RF_DEADLINE`, `RF_HEARTBEAT`, `RF_OWNER_EXIT`, `RF_STACK`, `RF_MEMORY`, `RF_EXCEPTION`.
- `rf_fault(newest, &record)` returns newest-first from ring; `RF_EMPTY` if none.
- `RF_INJECTION` only: `rf_inject(cause, id)` (dispatcher) accepts simulated `RF_MEMORY`, `RF_EXCEPTION`, `RF_STACK` for a live task and trips. No hardware detection is inferred.

Host latch is observable only; target needs persistent fault record and independent output inhibit/watchdog (F02–F03 OPEN). Reference tests: `faults`, `loss`, `interrupts`.

## 8. Memory pool with software guards (ADR-0004)

Block fields: leading `head` mark, `requested` length, aligned 128-byte data, trailing `guard` mark, `quarantined` flag, `id`. Alignment/offset static assertions are compile-time checked.

- `rf_alloc(bytes, &token, &data)`: kernel active/not inhibited; `1 <= bytes <= 128`, non-null args. Selects first non-quarantined free block; returns `RF_RANGE` if ID sequence exhausted, else `RF_FULL` and increments failures. Fills all 128 data bytes with `0xA5`, zeroes requested bytes, sets both marks and requested length, updates used/peak.
- `rf_validate(id)` / `rf_release(id)`: valid block must have both marks, requested ≤ 128, and all bytes from requested to 128 equal `0xA5`. On mismatch: mark quarantined, clear ID, decrement used, increment quarantined, return `RF_CORRUPT` (block not reusable until reset/shutdown). `release` additionally clears ID/decrements used after validation. Stale IDs return `RF_STALE`.
- `rf_pool_stats()` returns used/peak/quarantined/failures. `RF_INJECTION` helpers `rf_damage_guard`/`rf_damage_head` corrupt marks for tests.
- **Not covered:** writes inside requested bytes, concurrent writes during use, stale pointers into reused blocks, buffer overflow prevention, MPU/MMU, ECC or DMA corruption. Reference tests: `pool`, `stress`, `faults`.

## 9. Bounded FIFO queues

`rf_queue` is caller-owned (data[32][128], lengths[32], head, used, capacity). `rf_queue_init(q, depth)` requires 1 ≤ depth ≤ 32. `rf_send(q, src, n)` requires 1 ≤ n ≤ 128, sensible queue metadata, returns `RF_FULL` if used==capacity; copies bytes and length. `rf_receive(q, dst, capacity, &actual)` validates metadata; empty → `RF_EMPTY`; malformed stored length → `RF_CORRUPT`; short destination → `RF_RANGE` leaving head/queue unchanged; else copies, sets `actual`, advances head, decrements used. Depth 1 is a non-overwriting mailbox. No blocking receive/cancel (I05 OPEN), no concurrent access or wire format. Reference tests: `channels`, `stress`.

## 10. Host HAL and host port boundaries

- `rf_read`/`rf_write` copy into/out of caller `rf_store` only after overflow-safe check `pos <= 4096 && count <= 4096 - pos`; invalid/null → `RF_INVALID`, out-of-range/wrap lengths → `RF_RANGE`. No persistence, CRC, erase/write semantics or atomic commit.
- `ports/host/posix.c`: one thread per simulated task; single-active-task handshake ensures only one task thread or dispatcher runs at a time. Kernel executes only in caller/dispatcher; `port_enter` resumes task, `port_leave` parks it. Threads joined at delete/shutdown. Not pre-emptive, 1 MiB host stack per task.
- `ports/host/windows.c`: baseline fiber port retained, **not executed** in this verification. Not credited.
- Separate `ports/leon3/` (QEMU `leon3_generic` development boot, ADR-0008) compiles the unchanged core source set plus `hal/host.c` with locally built GCC 14.2.0/binutils 2.43 and `-mflat -msoft-float`; it uses cooperative flat-register switching, static unguarded stacks, emulated GPTimer0 IRQ6 counting with explicit `rf_advance(1)` in the boot loop, and polled UART. It is emulator-development evidence only (`requirements/Trace-QEMU.csv`), not a target BSP, pre-emption, timing, security or flight result.
- Draft target files under `ports/gr740/` are not part of this API implementation and are unverified.

## 11. Verified behaviour versus open gaps

Host-verified: lifecycle and reset ID handling, scheduler priority/rotation/accounting, checked time/overflow rejection, late periodic phase, timers/notifications, simulated IRQs, FIFO queue semantics, semaphores/mutexes/inheritance/FIFO wait order, pool guards/quarantine, monitor/fault ring/latch, stress capacities, campaign/loss scenarios. Evidence: 16 CTest names in three configurations, 24 TUs static analysis, see [Verification.md](Verification.md).

Open: target pre-emption/context save, static target stacks, calibrated hardware timebase, multicore/DMA timing, memory protection and ECC, persistent storage, hardware watchdog, multi-mutex/blocking IPC, mission/security/boot/redundancy/PDHU functions, dedicated missed-counter boundary test, Windows port. The separate LEON3/QEMU development boot exercise is emulator-only and does not change these OPEN rows. See [Trace.csv](../requirements/Trace.csv), supplementary [Trace-QEMU.csv](../requirements/Trace-QEMU.csv) and [Known-Issues.md](Known-Issues.md).
