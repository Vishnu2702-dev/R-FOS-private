#ifndef RFOS_H
#define RFOS_H
#include <stdbool.h>
#include <stddef.h>
#include <stdint.h>

#define RF_TASKS 32u
#define RF_LEVELS 8u
#define RF_TIMERS 16u
#define RF_IRQS 16u
#define RF_RECORDS 16u
typedef uint64_t rf_id;
typedef void (*rf_entry)(void *);
typedef enum {
    RF_OK,
    RF_INVALID,
    RF_STATE,
    RF_FULL,
    RF_EMPTY,
    RF_STALE,
    RF_RANGE,
    RF_BUSY,
    RF_TIMEOUT,
    RF_OWNER,
    RF_LIMIT,
    RF_IDLE,
    RF_TRIP,
    RF_CORRUPT,
    RF_UNSUPPORTED
} rf_status;
typedef enum { RF_STOPPED, RF_READY, RF_RUNNING, RF_SLEEP, RF_SUSPENDED, RF_WAITING } rf_state;
typedef struct {
    rf_id id;
    rf_state state;
    uint8_t priority, effective;
    uint64_t ticks, dispatches, max_slice;
} rf_info;
typedef struct {
    uint64_t now, busy, idle, switches, lost;
    bool inhibited;
} rf_stats;
typedef enum {
    RF_DEADLINE,
    RF_HEARTBEAT,
    RF_OWNER_EXIT,
    RF_STACK,
    RF_MEMORY,
    RF_EXCEPTION
} rf_cause;
typedef struct {
    uint64_t tick;
    rf_id task;
    rf_cause cause;
} rf_record;
rf_status rf_init(void);
rf_status rf_shutdown(void);
rf_status rf_run(uint32_t budget);
rf_status rf_create(uint8_t priority, rf_entry entry, void *arg, rf_id *out);
rf_status rf_delete(rf_id id);
rf_status rf_suspend(rf_id id);
rf_status rf_resume(rf_id id);
rf_status rf_priority(rf_id id, uint8_t priority);
rf_status rf_get(rf_id id, rf_info *out);
rf_id rf_self(void);
rf_stats rf_metrics(void);
rf_status rf_yield(void);
rf_status rf_sleep(uint64_t duration);
rf_status rf_tick(void);
rf_status rf_advance(uint64_t delta);
rf_status rf_monitor(rf_id id, uint64_t deadline, uint64_t heartbeat_period);
rf_status rf_beat(void);
rf_status rf_fault(unsigned newest, rf_record *out);
#ifdef RF_INJECTION
rf_status rf_inject(rf_cause cause, rf_id id);
#endif
rf_status rf_notify(rf_id id, uint32_t flags);
rf_status rf_wait(uint32_t mask, bool all, uint64_t timeout, uint32_t *received);
rf_status rf_timer(rf_id destination, uint32_t flags, uint64_t delay, uint64_t period, rf_id *out);
rf_status rf_cancel(rf_id timer);
rf_status rf_overruns(rf_id timer, uint64_t *missed);
#endif
