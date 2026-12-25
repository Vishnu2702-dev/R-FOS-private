#include "private.h"
#include "rf_ipc.h"
typedef struct {
    rf_id id;
    wait_kind type;
    task *owner;
    unsigned count, maximum;
} resource;
static resource objects[RF_OBJECTS];
void sync_reset(void) {
    for (unsigned i = 0; i < RF_OBJECTS; i++) {
        objects[i] = (resource){0};
    }
}
static resource *find(rf_id id, wait_kind type) {
    if (k.active && id && !k.stats.inhibited) {
        for (unsigned i = 0; i < RF_OBJECTS; i++) {
            if (objects[i].id == id && (type == W_NONE || objects[i].type == type)) {
                return &objects[i];
            }
        }
    }
    return NULL;
}
static rf_status allocate(wait_kind type, unsigned initial, unsigned maximum, rf_id *out) {
    if (!k.active || k.current || k.stats.inhibited) {
        return RF_STATE;
    }
    if (!out || !maximum || initial > maximum) {
        return RF_INVALID;
    }
    for (unsigned i = 0; i < RF_OBJECTS; i++) {
        if (objects[i].id) {
            continue;
        }
        rf_id id = next_id();
        if (!id) {
            return RF_RANGE;
        }
        objects[i] = (resource){.id = id, .type = type, .count = initial, .maximum = maximum};
        *out = id;
        return RF_OK;
    }
    return RF_FULL;
}
rf_status rf_sem(unsigned initial, unsigned maximum, rf_id *out) {
    return allocate(W_SEM, initial, maximum, out);
}
rf_status rf_mutex(rf_id *out) {
    return allocate(W_MUTEX, 0, 1, out);
}
static task *best_waiter(const resource *obj) {
    task *best = NULL;
    for (unsigned i = 0; i < RF_TASKS; i++) {
        task *t = &k.tasks[i];
        if (t->wait != obj->type || t->object != obj) {
            continue;
        }
        if (!best || t->info.effective < best->info.effective ||
            (t->info.effective == best->info.effective && t->wait_seq < best->wait_seq)) {
            best = t;
        }
    }
    return best;
}
rf_status rf_destroy(rf_id id) {
    if (k.current) {
        return RF_STATE;
    }
    resource *r = find(id, W_NONE);
    if (!r) {
        return RF_STALE;
    }
    if (r->owner || best_waiter(r)) {
        return RF_BUSY;
    }
    *r = (resource){0};
    return RF_OK;
}
static rf_status wait_on(resource *obj, uint64_t timeout) {
    if (!timeout) {
        return RF_BUSY;
    }
    if (k.current->held) {
        return RF_STATE;
    }
    if (timeout > UINT64_MAX - k.stats.now) {
        return RF_RANGE;
    }
    task *t = k.current;
    t->wake = k.stats.now + timeout;
    t->object = obj;
    t->wait = obj->type;
    t->wait_seq = ++k.wait_clock;
    recompute();
    park(RF_WAITING);
    return t->result;
}
static void wake(task *t) {
    t->wait = W_NONE;
    t->object = NULL;
    t->result = RF_OK;
    t->info.state = RF_READY;
}
rf_status rf_take(rf_id id, uint64_t timeout) {
    if (!k.current) {
        return RF_STATE;
    }
    resource *obj = find(id, W_SEM);
    if (!obj) {
        return RF_STALE;
    }
    if (!obj->count) {
        return wait_on(obj, timeout);
    }
    obj->count--;
    return RF_OK;
}
rf_status rf_give(rf_id id) {
    resource *obj = find(id, W_SEM);
    if (!obj) {
        return RF_STALE;
    }
    task *t = best_waiter(obj);
    if (t) {
        wake(t);
        reschedule();
        return RF_OK;
    }
    if (obj->count == obj->maximum) {
        return RF_FULL;
    }
    obj->count++;
    return RF_OK;
}
rf_status rf_lock(rf_id id, uint64_t timeout) {
    if (!k.current || k.current->held) {
        return RF_STATE;
    }
    resource *obj = find(id, W_MUTEX);
    if (!obj) {
        return RF_STALE;
    }
    if (obj->owner) {
        return wait_on(obj, timeout);
    }
    obj->owner = k.current;
    k.current->held = obj;
    return RF_OK;
}
rf_status rf_unlock(rf_id id) {
    if (!k.current) {
        return RF_STATE;
    }
    resource *obj = find(id, W_MUTEX);
    if (!obj) {
        return RF_STALE;
    }
    if (obj->owner != k.current) {
        return RF_OWNER;
    }
    k.current->held = NULL;
    task *t = best_waiter(obj);
    obj->owner = t;
    if (t) {
        t->held = obj;
        wake(t);
    }
    recompute();
    reschedule();
    return RF_OK;
}
