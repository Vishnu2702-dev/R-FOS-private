/*
 * R-FOS LEON3/QEMU development boot self-test.
 *
 * Scope: this file runs on QEMU leon3_generic and exercises the flat-register
 * cooperative port plus kernel/FDIR/pool/IPC logic.  It is not a GR740 test,
 * not a pre-emption or latency measurement, and not flight qualification
 * evidence.  Logical kernel time is mostly advanced explicitly exactly as in
 * the host tests; phase 2 additionally exercises sleep wake after the physical
 * GPTimer0 interrupt path has been observed (time is still advanced explicitly
 * by the cooperative boot loop, not by an autonomous scheduler tick).
 */
#include "rfos.h"
#include "rf_ipc.h"
#include "rf_pool.h"
#include "rf_hal.h"
#include "leon3.h"

#include <stddef.h>

static void fail(const char *file, int line, const char *expr) __attribute__((noreturn));
static void fail_status(const char *file, int line, const char *expr, rf_status status)
    __attribute__((noreturn));

static void fail(const char *file, int line, const char *expr) {
    rf_console_puts("\n[FAIL] ");
    rf_console_puts(file);
    rf_console_puts(":");
    rf_console_u32((uint32_t)line);
    rf_console_puts(" ");
    rf_console_puts(expr);
    rf_console_puts("\nBOOT SELFTEST FAIL\n");
    rf_leon3_halt();
}

static void fail_status(const char *file, int line, const char *expr, rf_status status) {
    rf_console_puts("\n[FAIL] ");
    rf_console_puts(file);
    rf_console_puts(":");
    rf_console_u32((uint32_t)line);
    rf_console_puts(" ");
    rf_console_puts(expr);
    rf_console_puts(" status=");
    rf_console_u32((uint32_t)status);
    rf_console_puts("\nBOOT SELFTEST FAIL\n");
    rf_leon3_halt();
}

#define TCHECK(expr) ((expr) ? (void)0 : fail(__FILE__, __LINE__, #expr))
#define TOK(expr)                                                                                  \
    do {                                                                                           \
        rf_status status_ = (expr);                                                                \
        if (status_ != RF_OK) {                                                                    \
            fail_status(__FILE__, __LINE__, #expr, status_);                                       \
        }                                                                                          \
    } while (0)

static void print_u64_hex(uint64_t value) {
    rf_console_puts("0x");
    rf_console_hex32_plain((uint32_t)(value >> 32));
    rf_console_puts("_");
    rf_console_hex32_plain((uint32_t)value);
}

/* ------------------------------------------------------------------------- */
/* Physical tick accounting for the cooperative idle/sleep phase.            */
/* ------------------------------------------------------------------------- */

static uint32_t physical_tick_accounted;

static void physical_ticks_sync(void) {
    physical_tick_accounted = rf_timer_irq_count;
}

static bool wait_physical_tick_and_advance(void) {
    uint32_t guard = 0;
    while (rf_timer_irq_count == physical_tick_accounted) {
        guard++;
        if (guard >= 100000000u) {
            return false;
        }
    }
    /* Account for every interrupt observed so far.  If host scheduling
     * delayed this loop across multiple timer periods, still advance exactly
     * one logical tick for the wake assertion; the hardware counter itself is
     * reported separately and is not a calibrated timing measure. */
    physical_tick_accounted = rf_timer_irq_count;
    return rf_advance(1u) == RF_OK;
}

/* ------------------------------------------------------------------------- */
/* 1. Trap table, timer IRQ, software trap and ICC preservation.             */
/* ------------------------------------------------------------------------- */

static void phase_traps_and_timer(void) {
    rf_console_puts("[1] trap/timer/ICC\n");
    uint32_t target = rf_timer_irq_count + 3u;
    uint32_t guard = 0;
    while (rf_timer_irq_count < target && guard < 100000000u) {
        guard++;
    }
    TCHECK(rf_timer_irq_count >= target);
    uint32_t before_timer = rf_timer_irq_count;

    uint32_t marker = 0x5A5A1234u;
    TCHECK(rf_leon3_test_syscall_trap(marker) == marker);
    TCHECK(rf_swi_count == 1u);
    TCHECK(rf_unexpected_trap_count == 0u);

    TCHECK(rf_leon3_test_pending_irq_icc() == 1u);
    TCHECK(rf_timer_irq_count > before_timer);
    TCHECK(rf_swi_count == 1u);
    TCHECK(rf_unexpected_trap_count == 0u);

    rf_console_puts("  timer_irqs=");
    rf_console_u32(rf_timer_irq_count);
    rf_console_puts(" swi=");
    rf_console_u32(rf_swi_count);
    rf_console_puts(" unexpected=0 icc=preserved PASS\n");
}

/* ------------------------------------------------------------------------- */
/* 2. Physical GPTimer0 interrupt -> cooperative idle -> kernel sleep wake.   */
/* ------------------------------------------------------------------------- */

static volatile unsigned phys_stage;

static void phys_sleeper(void *arg) {
    (void)arg;
    phys_stage = 1u;
    TOK(rf_sleep(4u));
    phys_stage = 2u;
}

static void phase_physical_timer_sleep(void) {
    rf_console_puts("[2] physical timer -> kernel sleep\n");
    uint32_t timer_before = rf_timer_irq_count;
    TOK(rf_init());
    physical_ticks_sync();
    rf_id task;
    TOK(rf_create(1u, phys_sleeper, NULL, &task));
    TCHECK(rf_run(8u) == RF_IDLE);
    TCHECK(phys_stage == 1u);
    TCHECK(rf_metrics().now == 0u);

    uint32_t elapsed_ticks = 0;
    while (phys_stage != 2u && elapsed_ticks < 32u) {
        TCHECK(wait_physical_tick_and_advance());
        elapsed_ticks++;
        TCHECK(rf_run(8u) == RF_IDLE);
    }
    TCHECK(phys_stage == 2u);
    TCHECK(elapsed_ticks >= 4u);
    uint64_t now_after = rf_metrics().now;
    uint32_t timer_after = rf_timer_irq_count;
    TCHECK(now_after >= 4u);
    TCHECK(timer_after >= timer_before + 4u);
    TOK(rf_shutdown());

    rf_console_puts("  observed_ticks=");
    rf_console_u32(elapsed_ticks);
    rf_console_puts(" kernel_now=");
    print_u64_hex(now_after);
    rf_console_puts(" timer_irqs=");
    rf_console_u32(timer_before);
    rf_console_puts("->");
    rf_console_u32(timer_after);
    rf_console_puts(" PASS\n");
}

/* ------------------------------------------------------------------------- */
/* 3. Priority dispatch, sleep wake, tick, context resume and round-robin.    */
/* ------------------------------------------------------------------------- */

static unsigned dispatch_order[12];
static unsigned dispatch_count;

static void dispatch_high(void *arg) {
    (void)arg;
    dispatch_order[dispatch_count++] = 1u;
    TOK(rf_sleep(1u));
    dispatch_order[dispatch_count++] = 3u;
}

static void dispatch_low(void *arg) {
    (void)arg;
    volatile unsigned local = 41u;
    rf_id self = rf_self();
    dispatch_order[dispatch_count++] = 2u;
    TOK(rf_tick());
    TCHECK(local == 41u && self == rf_self());
    dispatch_order[dispatch_count++] = 4u;
}

static void dispatch_peer(void *arg) {
    unsigned tag = *(const unsigned *)arg;
    for (unsigned i = 0; i < 3u; ++i) {
        dispatch_order[dispatch_count++] = tag;
        TOK(rf_tick());
    }
}

static void phase_dispatch(void) {
    rf_console_puts("[3] dispatch/yield/sleep/round-robin\n");
    dispatch_count = 0;
    TOK(rf_init());
    rf_id low, high;
    TOK(rf_create(5u, dispatch_low, NULL, &low));
    TOK(rf_create(0u, dispatch_high, NULL, &high));
    TCHECK(rf_run(3u) == RF_LIMIT);

    rf_info info;
    TOK(rf_get(low, &info));
    TCHECK(info.ticks == 1u && info.max_slice == 1u && info.dispatches == 1u);
    TCHECK(rf_run(2u) == RF_IDLE);
    TCHECK(dispatch_count == 4u);
    for (unsigned i = 0; i < 4u; ++i) {
        TCHECK(dispatch_order[i] == i + 1u);
    }

    unsigned tag_a = 6u;
    unsigned tag_b = 7u;
    TOK(rf_create(2u, dispatch_peer, &tag_a, &low));
    TOK(rf_create(2u, dispatch_peer, &tag_b, &high));
    TCHECK(rf_run(10u) == RF_IDLE);
    TCHECK(dispatch_count == 10u);
    for (unsigned i = 4u; i < 10u; ++i) {
        TCHECK(dispatch_order[i] == 6u + (i % 2u));
    }

    TOK(rf_advance(3u));
    rf_stats stats = rf_metrics();
    TCHECK(stats.busy == 7u && stats.idle == 3u && stats.now == 10u && stats.switches == 12u);
    TOK(rf_shutdown());
    rf_console_puts("  order=1,2,3,4,6,7,6,7,6,7 switches=12 PASS\n");
}

/* ------------------------------------------------------------------------- */
/* 4. Notifications, bit masks and timeout.                                   */
/* ------------------------------------------------------------------------- */

static rf_id signal_receiver;
static unsigned signal_state;

static void signal_consume(void *arg) {
    (void)arg;
    uint32_t got = 0;
    TCHECK(rf_wait(1u, false, 0u, &got) == RF_EMPTY);
    TOK(rf_wait(3u, true, 5u, &got));
    TCHECK(got == 3u);
    signal_state = 1u;
    TOK(rf_wait(12u, false, 0u, &got));
    TCHECK(got == 4u);
    TCHECK(rf_wait(2u, false, 2u, &got) == RF_TIMEOUT);
    signal_state = 2u;
}

static void signal_publish(void *arg) {
    (void)arg;
    TOK(rf_notify(signal_receiver, 1u));
    TCHECK(!signal_state);
    TOK(rf_notify(signal_receiver, 6u));
    TCHECK(signal_state == 1u);
}

static void phase_signals(void) {
    rf_console_puts("[4] notifications/timeouts\n");
    signal_state = 0;
    TOK(rf_init());
    rf_id publisher;
    TOK(rf_create(0u, signal_consume, NULL, &signal_receiver));
    TOK(rf_create(2u, signal_publish, NULL, &publisher));
    TCHECK(rf_run(8u) == RF_IDLE && signal_state == 1u);
    TOK(rf_advance(2u));
    TCHECK(rf_run(8u) == RF_IDLE && signal_state == 2u);
    TCHECK(rf_notify(signal_receiver, 1u) == RF_STALE);
    TOK(rf_shutdown());
    rf_console_puts("  notification+timeout PASS\n");
}

/* ------------------------------------------------------------------------- */
/* 5. Semaphores, blocking take timeout, destroy busy/free.                   */
/* ------------------------------------------------------------------------- */

static rf_id sync_a, sync_b;
static unsigned sync_state;

static void sync_wait_task(void *arg) {
    (void)arg;
    TOK(rf_take(sync_a, 0u));
    TOK(rf_take(sync_a, 0u));
    TCHECK(rf_take(sync_a, 0u) == RF_BUSY);
    TOK(rf_take(sync_b, 2u));
    sync_state = 1u;
    TCHECK(rf_take(sync_b, 2u) == RF_TIMEOUT);
    sync_state = 2u;
}

static void phase_semaphores(void) {
    rf_console_puts("[5] semaphores/timeout\n");
    sync_state = 0;
    TOK(rf_init());
    TOK(rf_sem(0u, 1u, &sync_b));
    TOK(rf_sem(2u, 2u, &sync_a));
    TCHECK(rf_give(sync_a) == RF_FULL);
    rf_id task;
    TOK(rf_create(0u, sync_wait_task, NULL, &task));
    TCHECK(rf_run(2u) == RF_IDLE);
    TCHECK(rf_destroy(sync_b) == RF_BUSY);
    TOK(rf_give(sync_b));
    TCHECK(rf_run(2u) == RF_IDLE && sync_state == 1u);
    TOK(rf_advance(2u));
    TCHECK(rf_run(2u) == RF_IDLE && sync_state == 2u);
    TOK(rf_give(sync_b));
    TCHECK(rf_give(sync_b) == RF_FULL);
    TOK(rf_destroy(sync_b));
    TCHECK(rf_give(sync_b) == RF_STALE);
    TOK(rf_shutdown());
    rf_console_puts("  semaphore+timeout PASS\n");
}

/* ------------------------------------------------------------------------- */
/* 6. Mutex ownership, priority inheritance, timeout and owner-exit trip.      */
/* ------------------------------------------------------------------------- */

static rf_id inheritance_lock, inheritance_low_id;
static unsigned inheritance_stage;

static void inheritance_low(void *arg) {
    (void)arg;
    TOK(rf_lock(inheritance_lock, 0u));
    TCHECK(rf_lock(inheritance_lock, 1u) == RF_STATE);
    TCHECK(rf_sleep(1u) == RF_STATE);
    TOK(rf_yield());
    rf_info info;
    TOK(rf_get(rf_self(), &info));
    TCHECK(info.effective == 0u);
    inheritance_stage = 1u;
    TOK(rf_unlock(inheritance_lock));
    TCHECK(inheritance_stage == 3u);
    TOK(rf_get(rf_self(), &info));
    TCHECK(info.effective == 6u);
    inheritance_stage = 4u;
}

static void inheritance_high(void *arg) {
    (void)arg;
    TCHECK(rf_unlock(inheritance_lock) == RF_OWNER);
    TOK(rf_lock(inheritance_lock, 8u));
    TCHECK(inheritance_stage == 1u);
    inheritance_stage = 2u;
    TOK(rf_unlock(inheritance_lock));
}

static void inheritance_medium(void *arg) {
    (void)arg;
    TCHECK(inheritance_stage == 2u);
    inheritance_stage = 3u;
}

static void inheritance_expire(void *arg) {
    (void)arg;
    TCHECK(rf_lock(inheritance_lock, 1u) == RF_TIMEOUT);
}

static void inheritance_abandon(void *arg) {
    (void)arg;
    TOK(rf_lock(inheritance_lock, 0u));
}

static void phase_inheritance(void) {
    rf_console_puts("[6] mutex/priority-inheritance/FDIR owner-exit\n");
    inheritance_stage = 0;
    TOK(rf_init());
    TOK(rf_mutex(&inheritance_lock));
    TOK(rf_create(6u, inheritance_low, NULL, &inheritance_low_id));
    TCHECK(rf_run(1u) == RF_LIMIT);
    TCHECK(rf_delete(inheritance_low_id) == RF_BUSY);

    rf_id task;
    rf_info info;
    TOK(rf_create(1u, inheritance_expire, NULL, &task));
    TCHECK(rf_run(1u) == RF_LIMIT);
    TOK(rf_get(inheritance_low_id, &info));
    TCHECK(info.effective == 1u);
    TOK(rf_advance(1u));
    TOK(rf_get(inheritance_low_id, &info));
    TCHECK(info.effective == 6u);
    TCHECK(rf_run(1u) == RF_LIMIT);

    TOK(rf_create(0u, inheritance_high, NULL, &task));
    TOK(rf_create(2u, inheritance_medium, NULL, &task));
    TCHECK(rf_run(12u) == RF_IDLE && inheritance_stage == 4u);

    TOK(rf_create(0u, inheritance_abandon, NULL, &task));
    TCHECK(rf_run(2u) == RF_TRIP);
    rf_record record;
    TOK(rf_fault(0u, &record));
    TCHECK(record.cause == RF_OWNER_EXIT);
    TOK(rf_shutdown());
    rf_console_puts("  inheritance+owner-exit fault PASS\n");
}

/* ------------------------------------------------------------------------- */
/* 7. Equal-priority waiter ordering (RF-002 regression).                     */
/* ------------------------------------------------------------------------- */

static rf_id fairness_sem;
static unsigned fairness_acquired[4];
static unsigned fairness_count;

static void fairness_noop(void *arg) {
    (void)arg;
}

static void fairness_waiter(void *arg) {
    unsigned tag = *(const unsigned *)arg;
    TOK(rf_take(fairness_sem, 10u));
    fairness_acquired[fairness_count++] = tag;
}

static void fairness_giver(void *arg) {
    (void)arg;
    for (unsigned i = 0; i < 2u; ++i) {
        TOK(rf_give(fairness_sem));
        TOK(rf_sleep(1u));
    }
}

static void phase_fairness(void) {
    rf_console_puts("[7] waiter ordering RF-002\n");
    fairness_count = 0;
    TOK(rf_init());
    TOK(rf_sem(0u, 2u, &fairness_sem));
    rf_id hold0, hold1, waiter_a, waiter_b, giver_id;
    static unsigned tag_a = 1u;
    static unsigned tag_b = 2u;
    TOK(rf_create(1u, fairness_noop, NULL, &hold0));
    TOK(rf_suspend(hold0));
    TOK(rf_create(1u, fairness_noop, NULL, &hold1));
    TOK(rf_suspend(hold1));
    TOK(rf_create(2u, fairness_waiter, &tag_a, &waiter_a));
    TOK(rf_create(2u, fairness_waiter, &tag_b, &waiter_b));
    TOK(rf_delete(waiter_b));
    TCHECK(rf_run(1u) == RF_LIMIT);
    TOK(rf_delete(hold1));
    TOK(rf_create(2u, fairness_waiter, &tag_b, &waiter_b));
    TCHECK(rf_run(1u) == RF_LIMIT);
    TOK(rf_create(0u, fairness_giver, NULL, &giver_id));
    TCHECK(rf_run(1u) == RF_LIMIT);
    TCHECK(rf_run(1u) == RF_LIMIT);
    TCHECK(fairness_count == 1u && fairness_acquired[0] == 1u);
    TOK(rf_advance(1u));
    TCHECK(rf_run(1u) == RF_LIMIT);
    TCHECK(rf_run(1u) == RF_LIMIT);
    TCHECK(fairness_count == 2u && fairness_acquired[0] == 1u && fairness_acquired[1] == 2u);
    TOK(rf_shutdown());
    rf_console_puts("  acquisition order=1,2 PASS\n");
}

/* ------------------------------------------------------------------------- */
/* 8. Kernel timers, periodic overrun, cancel, 64-bit overflow boundaries.    */
/* ------------------------------------------------------------------------- */

static unsigned timer_calls;

static void timer_waiter(void *arg) {
    (void)arg;
    uint32_t bits;
    for (unsigned i = 0; i < 3u; ++i) {
        TOK(rf_wait(3u, false, 20u, &bits));
        TCHECK(bits == (i == 2u ? 2u : 1u));
        timer_calls++;
    }
}

static void phase_timers(void) {
    rf_console_puts("[8] timers/overrun/64-bit boundary\n");
    timer_calls = 0;
    TOK(rf_init());
    rf_id task, once, periodic;
    uint64_t missed = 0;
    TOK(rf_create(0u, timer_waiter, NULL, &task));
    TOK(rf_timer(task, 1u, 5u, 5u, &periodic));
    TOK(rf_timer(task, 2u, 16u, 0u, &once));
    TCHECK(rf_run(4u) == RF_IDLE);
    TOK(rf_advance(12u));
    TCHECK(rf_run(4u) == RF_IDLE && timer_calls == 1u);
    TOK(rf_overruns(periodic, &missed));
    TCHECK(missed == 1u);
    TOK(rf_advance(3u));
    TCHECK(rf_run(4u) == RF_IDLE && timer_calls == 2u);
    TOK(rf_cancel(periodic));
    TCHECK(rf_cancel(periodic) == RF_STALE);
    TOK(rf_advance(1u));
    TCHECK(rf_run(4u) == RF_IDLE && timer_calls == 3u);
    TCHECK(rf_cancel(once) == RF_STALE);
    TOK(rf_advance(UINT64_MAX - 17u));
    TOK(rf_create(0u, timer_waiter, NULL, &task));
    TCHECK(rf_timer(task, 1u, 2u, 0u, &once) == RF_RANGE);
    TOK(rf_timer(task, 1u, 1u, 1u, &once));
    TOK(rf_advance(1u));
    TCHECK(rf_advance(1u) == RF_RANGE && rf_metrics().now == UINT64_MAX);
    TCHECK(rf_cancel(once) == RF_STALE);
    uint64_t end_now = rf_metrics().now;
    TOK(rf_shutdown());
    rf_console_puts("  missed=1 now=");
    print_u64_hex(end_now);
    rf_console_puts(" PASS\n");
}

/* ------------------------------------------------------------------------- */
/* 9. FDIR heartbeat/deadline/injection, record retention and saturation.     */
/* ------------------------------------------------------------------------- */

static void fdir_silent(void *arg) {
    (void)arg;
    TOK(rf_sleep(100u));
}

static void fdir_pulse(void *arg) {
    (void)arg;
    TOK(rf_tick());
    TOK(rf_beat());
    TOK(rf_tick());
    TOK(rf_tick());
    TCHECK(false);
}

static void phase_fdir(void) {
    rf_console_puts("[9] FDIR heartbeat/deadline/injection\n");
    rf_id id;
    rf_record log;
    TOK(rf_init());
    TOK(rf_create(0u, fdir_pulse, NULL, &id));
    TOK(rf_monitor(id, 0u, 2u));
    TCHECK(rf_run(8u) == RF_TRIP);
    TOK(rf_fault(0u, &log));
    TCHECK(log.cause == RF_HEARTBEAT && log.tick == 3u);
    TCHECK(rf_run(1u) == RF_TRIP);
    TOK(rf_shutdown());

    TOK(rf_init());
    for (unsigned i = 0; i < RF_TASKS; ++i) {
        TOK(rf_create(2u, fdir_silent, NULL, &id));
        TOK(rf_monitor(id, 5u, 5u));
    }
    TCHECK(rf_run(40u) == RF_IDLE);
    TCHECK(rf_advance(5u) == RF_TRIP);
    TCHECK(rf_metrics().lost == 2u * RF_TASKS - RF_RECORDS);
    TOK(rf_fault(0u, &log));
    TCHECK(log.cause == RF_HEARTBEAT && log.task == id);
    TOK(rf_fault(1u, &log));
    TCHECK(log.cause == RF_DEADLINE && log.tick == 5u);
    TCHECK(rf_fault(RF_RECORDS, &log) == RF_EMPTY);
    TOK(rf_shutdown());

    const rf_cause causes[3] = {RF_STACK, RF_MEMORY, RF_EXCEPTION};
    for (unsigned i = 0; i < 3u; ++i) {
        TOK(rf_init());
        TOK(rf_create(0u, fdir_silent, NULL, &id));
        TCHECK(rf_inject(causes[i], id) == RF_TRIP);
        TCHECK(rf_run(2u) == RF_TRIP);
        TOK(rf_fault(0u, &log));
        TCHECK(log.cause == causes[i]);
        TOK(rf_shutdown());
    }
    rf_console_puts("  heartbeat+deadline+injection lost=48 PASS\n");
}

/* ------------------------------------------------------------------------- */
/* 10. Guarded memory pool.                                                   */
/* ------------------------------------------------------------------------- */

static void phase_pool(void) {
    rf_console_puts("[10] memory pool guards/quarantine\n");
    rf_id old, id;
    void *p;
    TOK(rf_init());
    TCHECK(rf_alloc(0u, &id, &p) == RF_INVALID);
    TOK(rf_alloc(RF_BYTES, &old, &p));
    TCHECK(((uintptr_t)p % _Alignof(max_align_t)) == 0u);
    ((unsigned char *)p)[0] = 7u;
    TOK(rf_release(old));
    TOK(rf_alloc(1u, &id, &p));
    TCHECK(id != old && ((unsigned char *)p)[0] == 0u);
    TCHECK(rf_release(old) == RF_STALE);
    TOK(rf_validate(id));
    TOK(rf_damage_guard(id));
    TCHECK(rf_release(id) == RF_CORRUPT);
    TCHECK(rf_pool_stats().quarantined == 1u && rf_pool_stats().used == 0u);
    TOK(rf_alloc(4u, &id, &p));
    TOK(rf_damage_head(id));
    TCHECK(rf_validate(id) == RF_CORRUPT);
    TCHECK(rf_pool_stats().quarantined == 2u && rf_pool_stats().used == 0u);
    TCHECK(rf_release(id) == RF_STALE);
    TOK(rf_alloc(1u, &id, &p));
    ((unsigned char *)p)[1] = 0x5Au;
    TCHECK(rf_release(id) == RF_CORRUPT);
    TCHECK(rf_pool_stats().quarantined == 3u && rf_pool_stats().used == 0u);
    for (unsigned i = 0; i < RF_BLOCKS - 3u; ++i) {
        TOK(rf_alloc(1u, &id, &p));
    }
    TCHECK(rf_alloc(1u, &id, &p) == RF_FULL);
    TOK(rf_shutdown());
    rf_console_puts("  head+tail+overrun quarantine=3 PASS\n");
}

/* ------------------------------------------------------------------------- */
/* 11. Queue, storage HAL and logical IRQ HAL.                               */
/* ------------------------------------------------------------------------- */

static rf_queue ipc_queue;
static rf_store hal_store;

static void phase_ipc_hal(void) {
    rf_console_puts("[11] queue/storage/logical-IRQ HAL\n");
    unsigned x = 1u, y = 2u, z = 3u;
    size_t n = 99u;
    TCHECK(rf_queue_init(&ipc_queue, 0u) == RF_INVALID);
    TOK(rf_queue_init(&ipc_queue, 1u));
    TOK(rf_send(&ipc_queue, &x, sizeof x));
    TCHECK(rf_send(&ipc_queue, &y, sizeof y) == RF_FULL);
    TCHECK(rf_receive(&ipc_queue, &z, 1u, &n) == RF_RANGE && z == 3u && n == 99u);
    TOK(rf_receive(&ipc_queue, &z, sizeof z, &n));
    TCHECK(z == 1u && n == sizeof x);
    TCHECK(rf_receive(&ipc_queue, &z, sizeof z, &n) == RF_EMPTY);
    TOK(rf_queue_init(&ipc_queue, 2u));
    TOK(rf_send(&ipc_queue, &x, sizeof x));
    TOK(rf_send(&ipc_queue, &y, sizeof y));
    TOK(rf_receive(&ipc_queue, &z, sizeof z, &n));
    TCHECK(z == 1u);
    TOK(rf_send(&ipc_queue, &x, sizeof x));
    TOK(rf_receive(&ipc_queue, &z, sizeof z, &n));
    TCHECK(z == 2u);
    ipc_queue.lengths[ipc_queue.head] = SIZE_MAX;
    TCHECK(rf_receive(&ipc_queue, &z, sizeof z, &n) == RF_CORRUPT);
    ipc_queue.head = SIZE_MAX;
    TCHECK(rf_send(&ipc_queue, &x, sizeof x) == RF_INVALID);

    uint8_t sx = 42u, sy = 0u;
    TOK(rf_write(&hal_store, RF_STORE_SIZE - 1u, &sx, 1u));
    TCHECK(rf_read(&hal_store, 1u, &sy, SIZE_MAX) == RF_RANGE);
    TCHECK(rf_write(&hal_store, SIZE_MAX, &sx, 2u) == RF_RANGE);
    TCHECK(rf_write(&hal_store, RF_STORE_SIZE, &sx, 1u) == RF_RANGE);
    TOK(rf_read(&hal_store, RF_STORE_SIZE - 1u, &sy, 1u));
    TCHECK(sx == sy);

    rf_console_puts("  queue+storage PASS\n");
}

static rf_id hal_listener_id;

static void hal_listener(void *arg) {
    (void)arg;
    uint32_t bits = 0;
    TOK(rf_wait(3u, true, 1u, &bits));
    TCHECK(bits == 3u);
}

static void phase_hal_irq(void) {
    TOK(rf_init());
    unsigned source = 0;
    TOK(rf_create(0u, hal_listener, NULL, &hal_listener_id));
    TCHECK(rf_run(2u) == RF_IDLE);
    TCHECK(rf_irq_raise(2u) == RF_INVALID);
    TOK(rf_irq_bind(2u, 4u, hal_listener_id, 1u));
    TOK(rf_irq_bind(4u, 0u, hal_listener_id, 2u));
    TOK(rf_irq_raise(2u));
    TOK(rf_irq_raise(4u));
    TCHECK(rf_irq_raise(2u) == RF_BUSY);
    TOK(rf_irq_service(&source));
    TCHECK(source == 4u);
    TOK(rf_irq_service(&source));
    TCHECK(source == 2u);
    TCHECK(rf_irq_service(&source) == RF_EMPTY);
    TCHECK(rf_run(2u) == RF_IDLE);
    TOK(rf_irq_raise(2u));
    TCHECK(rf_irq_service(&source) == RF_STALE);
    TOK(rf_shutdown());
    rf_console_puts("  logical IRQ priority/service PASS\n");
}

/* ------------------------------------------------------------------------- */
/* 12. Pool/queue stress and 32-task cooperative context stress.              */
/* ------------------------------------------------------------------------- */

#define STRESS_TURNS 64u
static uint32_t stress_counts[RF_TASKS];

static void stress_worker(void *arg) {
    uint32_t *count = arg;
    for (unsigned i = 0; i < STRESS_TURNS; ++i) {
        (*count)++;
        TOK(rf_tick());
    }
}

static void phase_stress(void) {
    rf_console_puts("[12] pool/queue/32-task stress\n");
    rf_id handles[RF_BLOCKS];
    rf_id task;
    void *ptr;
    TOK(rf_init());

    for (unsigned i = 0; i < RF_BLOCKS; ++i) {
        TOK(rf_alloc(RF_BYTES, &handles[i], &ptr));
    }
    TCHECK(rf_alloc(1u, &task, &ptr) == RF_FULL);
    TCHECK(rf_pool_stats().peak == RF_BLOCKS && rf_pool_stats().failures == 1u);
    for (unsigned i = 0; i < RF_BLOCKS; ++i) {
        TOK(rf_release(handles[i]));
    }

    TOK(rf_queue_init(&ipc_queue, RF_DEPTH));
    unsigned transfer_count = 0;
    for (unsigned round = 0; round < 32u; ++round) {
        for (unsigned i = 0; i < RF_DEPTH; ++i) {
            TOK(rf_send(&ipc_queue, &i, sizeof i));
        }
        {
            unsigned value = (unsigned)round;
            TCHECK(rf_send(&ipc_queue, &value, sizeof value) == RF_FULL);
        }
        for (unsigned i = 0; i < RF_DEPTH; ++i) {
            unsigned value = 0;
            size_t size = 0;
            TOK(rf_receive(&ipc_queue, &value, sizeof value, &size));
            TCHECK(size == sizeof value && value == i);
            transfer_count++;
        }
    }

    for (unsigned i = 0; i < RF_TASKS; ++i) {
        stress_counts[i] = 0;
        TOK(rf_create(3u, stress_worker, &stress_counts[i], &task));
    }
    TCHECK(rf_create(3u, stress_worker, NULL, &task) == RF_FULL);

    rf_id timer_token;
    for (unsigned i = 0; i < RF_TIMERS; ++i) {
        TOK(rf_timer(task, 1u, 1u, 17u, &timer_token));
    }
    TCHECK(rf_timer(task, 1u, 1u, 1u, &timer_token) == RF_FULL);

    TCHECK(rf_run(RF_TASKS * (STRESS_TURNS + 2u)) == RF_IDLE);
    for (unsigned i = 0; i < RF_TASKS; ++i) {
        TCHECK(stress_counts[i] == STRESS_TURNS);
    }
    rf_stats stats = rf_metrics();
    TCHECK(stats.busy == RF_TASKS * STRESS_TURNS);
    TCHECK(stats.now == RF_TASKS * STRESS_TURNS);
    TCHECK(stats.switches == RF_TASKS * (STRESS_TURNS + 1u));
    TOK(rf_shutdown());

    rf_console_puts("  pool_peak=64 queue_transfers=");
    rf_console_u32(transfer_count);
    rf_console_puts(" tasks=32 turns=");
    rf_console_u32(STRESS_TURNS);
    rf_console_puts(" PASS\n");
}

/* ------------------------------------------------------------------------- */

void rf_leon3_selftest(void) {
    phase_traps_and_timer();
    phase_physical_timer_sleep();
    phase_dispatch();
    phase_signals();
    phase_semaphores();
    phase_inheritance();
    phase_fairness();
    phase_timers();
    phase_fdir();
    phase_pool();
    phase_ipc_hal();
    phase_hal_irq();
    phase_stress();

    TCHECK(rf_unexpected_trap_count == 0u);
    TCHECK(rf_swi_count == 1u);
    rf_console_puts("\nBOOT SELFTEST PASS (LEON3/QEMU development scope only)\n");
    rf_console_puts("final_timer_irqs=");
    rf_console_u32(rf_timer_irq_count);
    rf_console_puts(" swi=");
    rf_console_u32(rf_swi_count);
    rf_console_puts(" unexpected=0\n");
}
