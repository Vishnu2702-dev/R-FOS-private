#include "private.h"
static bool match(const task *t) {
    uint32_t hit = t->mask & t->bits;
    return t->all ? hit == t->mask : hit != 0;
}
void signal_bits(task *t, uint32_t flags) {
    t->bits |= flags;
    if (t->wait == W_FLAGS && match(t)) {
        t->result = RF_OK;
        t->wait = W_NONE;
        t->info.state = RF_READY;
    }
}
rf_status rf_notify(rf_id id, uint32_t flags) {
    if (!flags) {
        return RF_INVALID;
    }
    if (!k.active || k.stats.inhibited) {
        return RF_STATE;
    }
    task *t = lookup(id);
    if (!t) {
        return RF_STALE;
    }
    signal_bits(t, flags);
    reschedule();
    return RF_OK;
}
rf_status rf_wait(uint32_t mask, bool all, uint64_t timeout, uint32_t *out) {
    task *t = k.current;
    if (!t) {
        return RF_STATE;
    }
    if (!mask || !out) {
        return RF_INVALID;
    }
    t->mask = mask;
    t->all = all;
    if (!match(t)) {
        if (!timeout) {
            return RF_EMPTY;
        }
        if (t->held) {
            return RF_STATE;
        }
        if (timeout > UINT64_MAX - k.stats.now) {
            return RF_RANGE;
        }
        t->wake = k.stats.now + timeout;
        t->wait = W_FLAGS;
        t->wait_seq = ++k.wait_clock;
        park(RF_WAITING);
        if (t->result != RF_OK) {
            return t->result;
        }
    }
    *out = t->bits & mask;
    t->bits &= ~mask;
    return RF_OK;
}
/* Only one mutex may be held. A holder cannot block on another object. */
void recompute(void) {
    for (unsigned i = 0; i < RF_TASKS; i++) {
        k.tasks[i].info.effective = k.tasks[i].info.priority;
    }
    for (unsigned i = 0; i < RF_TASKS; i++) {
        task *w = &k.tasks[i];
        if (w->wait != W_MUTEX) {
            continue;
        }
        for (unsigned n = 0; n < RF_TASKS; n++) {
            task *owner = &k.tasks[n];
            if (owner->held == w->object && owner->info.effective > w->info.priority) {
                owner->info.effective = w->info.priority;
            }
        }
    }
}
