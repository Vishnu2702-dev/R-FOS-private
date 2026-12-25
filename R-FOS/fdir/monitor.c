#include "private.h"
void trip(task *t, rf_cause cause) {
    k.log[k.next] = (rf_record){k.stats.now, t ? t->info.id : 0, cause};
    k.next = (k.next + 1u) % RF_RECORDS;
    if (k.records < RF_RECORDS) {
        k.records++;
    } else {
        increment(&k.stats.lost);
    }
    k.stats.inhibited = true;
}
rf_status rf_fault(unsigned newest, rf_record *out) {
    if (!out) {
        return RF_INVALID;
    }
    if (newest >= k.records) {
        return RF_EMPTY;
    }
    *out = k.log[(k.next + RF_RECORDS - 1u - newest) % RF_RECORDS];
    return RF_OK;
}
#ifdef RF_INJECTION
rf_status rf_inject(rf_cause cause, rf_id id) {
    if (!k.active || k.current || k.stats.inhibited) {
        return RF_STATE;
    }
    if (cause != RF_MEMORY && cause != RF_EXCEPTION && cause != RF_STACK) {
        return RF_INVALID;
    }
    task *t = lookup(id);
    if (!t) {
        return RF_STALE;
    }
    trip(t, cause);
    return RF_TRIP;
}
#endif
rf_status rf_monitor(rf_id id, uint64_t deadline, uint64_t period) {
    task *t = lookup(id);
    if (!t) {
        return RF_STALE;
    }
    if (k.stats.inhibited || k.current) {
        return RF_STATE;
    }
    if ((deadline && deadline <= k.stats.now) || period > UINT64_MAX - k.stats.now) {
        return RF_RANGE;
    }
    t->deadline = deadline;
    t->heartbeat = period;
    t->expiry = period ? k.stats.now + period : 0;
    return RF_OK;
}
rf_status rf_beat(void) {
    if (!k.current || !k.current->heartbeat) {
        return RF_STATE;
    }
    if (k.current->heartbeat > UINT64_MAX - k.stats.now) {
        return RF_RANGE;
    }
    k.current->expiry = k.stats.now + k.current->heartbeat;
    return RF_OK;
}
void monitor_check(void) {
    for (unsigned i = 0; i < RF_TASKS; i++) {
        task *t = &k.tasks[i];
        if (t->deadline && k.stats.now >= t->deadline) {
            t->deadline = 0;
            trip(t, RF_DEADLINE);
        }
        if (t->expiry && k.stats.now >= t->expiry) {
            t->expiry = 0;
            trip(t, RF_HEARTBEAT);
        }
    }
}
