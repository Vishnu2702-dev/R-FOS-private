#include "private.h"
kernel k;
static rf_id sequence;
rf_id next_id(void) {
    if (sequence == UINT64_MAX) {
        return 0;
    }
    return ++sequence;
}
task *lookup(rf_id id) {
    if (!k.active || !id) {
        return NULL;
    }
    for (unsigned i = 0; i < RF_TASKS; i++) {
        if (k.tasks[i].info.id == id) {
            return &k.tasks[i];
        }
    }
    return NULL;
}
rf_status rf_init(void) {
    if (k.active || !port_begin()) {
        return RF_STATE;
    }
    k = (kernel){.active = true};
    timers_reset();
    irq_reset();
    sync_reset();
    pool_reset();
    return RF_OK;
}
rf_status rf_shutdown(void) {
    if (!k.active || k.current) {
        return RF_STATE;
    }
    for (unsigned i = 0; i < RF_TASKS; i++) {
        port_delete(i);
    }
    pool_reset();
    bool released = port_end();
    k = (kernel){0};
    return released ? RF_OK : RF_STATE;
}
rf_id rf_self(void) {
    return k.current ? k.current->info.id : 0;
}
rf_stats rf_metrics(void) {
    return k.stats;
}
rf_status rf_get(rf_id id, rf_info *out) {
    task *t = lookup(id);
    if (!out) {
        return RF_INVALID;
    }
    if (!t) {
        return RF_STALE;
    }
    *out = t->info;
    return RF_OK;
}
void park(rf_state state) {
    k.current->info.state = state;
    port_leave();
}
static void start(void) {
    task *t = k.current;
    t->entry(t->arg);
    if (t->held) {
        trip(t, RF_OWNER_EXIT);
    }
    park(RF_STOPPED);
}
static void release(unsigned i) {
    timers_detach(k.tasks[i].info.id);
    port_delete(i);
    k.tasks[i] = (task){0};
}
rf_status rf_create(uint8_t priority, rf_entry entry, void *arg, rf_id *out) {
    if (!k.active || k.current || k.stats.inhibited) {
        return RF_STATE;
    }
    if (priority >= RF_LEVELS || !entry || !out) {
        return RF_INVALID;
    }
    for (unsigned i = 0; i < RF_TASKS; i++) {
        if (k.tasks[i].info.id) {
            continue;
        }
        rf_id id = next_id();
        if (!id) {
            return RF_RANGE;
        }
        if (!port_create(i, start)) {
            return RF_FULL;
        }
        k.tasks[i] = (task){
            .info = {.id = id, .state = RF_READY, .priority = priority, .effective = priority},
            .entry = entry,
            .arg = arg};
        *out = id;
        return RF_OK;
    }
    return RF_FULL;
}
rf_status rf_delete(rf_id id) {
    if (!k.active || k.current || k.stats.inhibited) {
        return RF_STATE;
    }
    task *t = lookup(id);
    if (!t) {
        return RF_STALE;
    }
    if (t->held) {
        return RF_BUSY;
    }
    release((unsigned)(t - k.tasks));
    recompute();
    return RF_OK;
}
rf_status rf_suspend(rf_id id) {
    task *t = lookup(id);
    if (!t) {
        return RF_STALE;
    }
    if (t->info.state != RF_READY || t->held || k.stats.inhibited) {
        return RF_STATE;
    }
    t->info.state = RF_SUSPENDED;
    return RF_OK;
}
rf_status rf_resume(rf_id id) {
    task *t = lookup(id);
    if (!t) {
        return RF_STALE;
    }
    if (t->info.state != RF_SUSPENDED || k.stats.inhibited) {
        return RF_STATE;
    }
    t->info.state = RF_READY;
    reschedule();
    return RF_OK;
}
rf_status rf_priority(rf_id id, uint8_t priority) {
    task *t = lookup(id);
    if (!t) {
        return RF_STALE;
    }
    if (priority >= RF_LEVELS) {
        return RF_INVALID;
    }
    if (k.stats.inhibited) {
        return RF_STATE;
    }
    t->info.priority = priority;
    recompute();
    reschedule();
    return RF_OK;
}
void reschedule(void) {
    if (!k.current) {
        return;
    }
    for (unsigned i = 0; i < RF_TASKS; ++i) {
        task *t = &k.tasks[i];
        if (t->info.state == RF_READY && t->info.effective < k.current->info.effective) {
            park(RF_READY);
            return;
        }
    }
}
rf_status rf_yield(void) {
    if (!k.current) {
        return RF_STATE;
    }
    park(RF_READY);
    return RF_OK;
}
rf_status rf_sleep(uint64_t duration) {
    if (!k.current || k.current->held) {
        return RF_STATE;
    }
    if (!duration || duration > UINT64_MAX - k.stats.now) {
        return RF_RANGE;
    }
    k.current->wake = k.stats.now + duration;
    park(RF_SLEEP);
    return RF_OK;
}
static unsigned pick(void) {
    for (unsigned p = 0; p < RF_LEVELS; p++) {
        for (unsigned n = 0; n < RF_TASKS; n++) {
            unsigned i = (k.cursor[p] + n) % RF_TASKS;
            const rf_info *v = &k.tasks[i].info;
            if (v->state == RF_READY && v->effective == p) {
                k.cursor[p] = (i + 1u) % RF_TASKS;
                return i;
            }
        }
    }
    return RF_TASKS;
}
rf_status rf_run(uint32_t budget) {
    if (!k.active || k.current) {
        return RF_STATE;
    }
    if (k.stats.inhibited) {
        return RF_TRIP;
    }
    for (uint32_t n = 0; n < budget; n++) {
        unsigned i = pick();
        if (i == RF_TASKS) {
            return RF_IDLE;
        }
        task *t = &k.tasks[i];
        k.current = t;
        t->info.state = RF_RUNNING;
        increment(&t->info.dispatches);
        increment(&k.stats.switches);
        uint64_t before = t->info.ticks;
        port_enter(i);
        k.current = NULL;
        uint64_t slice = t->info.ticks - before;
        if (slice > t->info.max_slice) {
            t->info.max_slice = slice;
        }
        if (k.stats.inhibited) {
            return RF_TRIP;
        }
        if (t->info.state == RF_STOPPED) {
            release(i);
        }
    }
    return RF_LIMIT;
}
