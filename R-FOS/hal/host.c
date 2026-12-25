#include "private.h"
#include "rf_hal.h"
typedef struct {
    rf_id id;
    uint8_t priority;
    uint32_t mask;
    bool pending;
} line;
static line lines[RF_IRQS];
void irq_reset(void) {
    for (unsigned i = 0; i < RF_IRQS; i++) {
        lines[i] = (line){0};
    }
}
rf_status rf_irq_bind(unsigned source, uint8_t priority, rf_id id, uint32_t mask) {
    if (k.current || !k.active || k.stats.inhibited) {
        return RF_STATE;
    }
    if (source >= RF_IRQS || priority >= RF_LEVELS || !mask) {
        return RF_INVALID;
    }
    if (!lookup(id)) {
        return RF_STALE;
    }
    if (lines[source].pending) {
        return RF_BUSY;
    }
    lines[source] = (line){id, priority, mask, false};
    return RF_OK;
}
rf_status rf_irq_raise(unsigned source) {
    if (!k.active || k.stats.inhibited) {
        return RF_STATE;
    }
    if (source >= RF_IRQS || !lines[source].id) {
        return RF_INVALID;
    }
    if (lines[source].pending) {
        return RF_BUSY;
    }
    lines[source].pending = true;
    return RF_OK;
}
rf_status rf_irq_service(unsigned *source) {
    if (!k.active || k.stats.inhibited) {
        return RF_STATE;
    }
    if (!source) {
        return RF_INVALID;
    }
    unsigned best = RF_IRQS;
    for (unsigned i = 0; i < RF_IRQS; i++) {
        if (lines[i].pending && (best == RF_IRQS || lines[i].priority < lines[best].priority)) {
            best = i;
        }
    }
    if (best == RF_IRQS) {
        return RF_EMPTY;
    }
    *source = best;
    lines[best].pending = false;
    return rf_notify(lines[best].id, lines[best].mask);
}
static bool fits(size_t pos, size_t count) {
    return pos <= RF_STORE_SIZE && count <= RF_STORE_SIZE - pos;
}
rf_status rf_read(const rf_store *store, size_t pos, void *dst, size_t count) {
    if (!store || !dst) {
        return RF_INVALID;
    }
    if (!fits(pos, count)) {
        return RF_RANGE;
    }
    uint8_t *bytes = dst;
    for (size_t i = 0; i < count; i++) {
        bytes[i] = store->bytes[pos + i];
    }
    return RF_OK;
}
rf_status rf_write(rf_store *store, size_t pos, const void *src, size_t count) {
    if (!store || !src) {
        return RF_INVALID;
    }
    if (!fits(pos, count)) {
        return RF_RANGE;
    }
    const uint8_t *bytes = src;
    for (size_t i = 0; i < count; i++) {
        store->bytes[pos + i] = bytes[i];
    }
    return RF_OK;
}
