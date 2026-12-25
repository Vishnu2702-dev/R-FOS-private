#include "private.h"
typedef struct {
    rf_id id, destination;
    uint64_t due, period, missed;
    uint32_t flags;
} timer_slot;
static timer_slot timers[RF_TIMERS];
void timers_reset(void) {
    for (unsigned i = 0; i < RF_TIMERS; i++) {
        timers[i] = (timer_slot){0};
    }
}
void timers_detach(rf_id id) {
    for (unsigned i = 0; i < RF_TIMERS; i++) {
        if (timers[i].destination == id) {
            timers[i] = (timer_slot){0};
        }
    }
}
static timer_slot *find_timer(rf_id id) {
    for (unsigned i = 0; i < RF_TIMERS; i++) {
        if (id && timers[i].id == id) {
            return &timers[i];
        }
    }
    return NULL;
}
rf_status rf_timer(rf_id id, uint32_t flags, uint64_t delay, uint64_t period, rf_id *out) {
    if (!k.active || k.stats.inhibited) {
        return RF_STATE;
    }
    if (!flags || !out || !delay) {
        return RF_INVALID;
    }
    if (!lookup(id)) {
        return RF_STALE;
    }
    if (delay > UINT64_MAX - k.stats.now) {
        return RF_RANGE;
    }
    for (unsigned i = 0; i < RF_TIMERS; i++) {
        if (timers[i].id) {
            continue;
        }
        rf_id token = next_id();
        if (!token) {
            return RF_RANGE;
        }
        timers[i] = (timer_slot){.id = token,
                                 .destination = id,
                                 .flags = flags,
                                 .period = period,
                                 .due = k.stats.now + delay};
        *out = token;
        return RF_OK;
    }
    return RF_FULL;
}
rf_status rf_cancel(rf_id id) {
    if (!k.active) {
        return RF_STATE;
    }
    timer_slot *p = find_timer(id);
    if (!p) {
        return RF_STALE;
    }
    *p = (timer_slot){0};
    return RF_OK;
}
rf_status rf_overruns(rf_id id, uint64_t *out) {
    if (!k.active) {
        return RF_STATE;
    }
    timer_slot *p = find_timer(id);
    if (!out) {
        return RF_INVALID;
    }
    if (!p) {
        return RF_STALE;
    }
    *out = p->missed;
    return RF_OK;
}
void timers_due(void) {
    for (unsigned i = 0; i < RF_TIMERS; i++) {
        timer_slot *p = &timers[i];
        if (!p->id || p->due > k.stats.now) {
            continue;
        }
        task *t = lookup(p->destination);
        if (t) {
            signal_bits(t, p->flags);
        }
        if (!p->period || !t) {
            *p = (timer_slot){0};
            continue;
        }
        uint64_t late = k.stats.now - p->due;
        uint64_t skipped = late / p->period;
        uint64_t delta = p->period - late % p->period;
        if (delta > UINT64_MAX - k.stats.now) {
            *p = (timer_slot){0};
            continue;
        }
        if (skipped > UINT64_MAX - p->missed) {
            p->missed = UINT64_MAX;
        } else {
            p->missed += skipped;
        }
        p->due = k.stats.now + delta;
    }
}
static rf_status advance(uint64_t delta) {
    if (!k.active || k.stats.inhibited) {
        return RF_STATE;
    }
    if (!delta || delta > UINT64_MAX - k.stats.now) {
        return RF_RANGE;
    }
    k.stats.now += delta;
    if (k.current) {
        k.current->info.ticks += delta;
        k.stats.busy += delta;
    } else {
        k.stats.idle += delta;
    }
    for (unsigned i = 0; i < RF_TASKS; i++) {
        task *t = &k.tasks[i];
        if ((t->info.state == RF_SLEEP || t->info.state == RF_WAITING) && t->wake <= k.stats.now) {
            t->result = (t->info.state == RF_SLEEP) ? RF_OK : RF_TIMEOUT;
            t->info.state = RF_READY;
            t->wait = W_NONE;
            t->object = NULL;
        }
    }
    recompute();
    timers_due();
    monitor_check();
    return k.stats.inhibited ? RF_TRIP : RF_OK;
}
rf_status rf_advance(uint64_t delta) {
    if (k.current) {
        return RF_STATE;
    }
    return advance(delta);
}
rf_status rf_tick(void) {
    if (!k.current) {
        return RF_STATE;
    }
    rf_status result = advance(1);
    if (result == RF_TRIP) {
        park(RF_STOPPED);
    }
    if (result == RF_OK) {
        park(RF_READY);
    }
    return result;
}
