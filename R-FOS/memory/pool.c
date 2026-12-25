#include "private.h"
#include "rf_pool.h"
#define MARK UINT32_C(0x635a4f29)
#define FILL UINT8_C(0xa5)
/*
 * Each block carries a leading canary, the requested length and a trailing
 * canary. Bytes between the requested length and the fixed block capacity are
 * filled with FILL and checked on validation, so a write past the requested
 * size inside the block is detectable until the block is released. This is a
 * software diagnostic only: it does not prevent the write, does not cover
 * concurrent writes during use and is not memory protection.
 */
typedef struct {
    uint32_t head;
    uint32_t requested;
    _Alignas(max_align_t) unsigned char bytes[RF_BYTES];
    uint32_t guard;
    bool quarantined;
    rf_id id;
} block;
_Static_assert(_Alignof(block) >= _Alignof(max_align_t),
               "pool block must preserve max_align_t alignment");
_Static_assert(offsetof(block, guard) >= offsetof(block, bytes) + RF_BYTES,
               "trailing guard must follow data");
_Static_assert(offsetof(block, bytes) % _Alignof(max_align_t) == 0,
               "data must start at a max_align_t offset");
static block blocks[RF_BLOCKS];
static rf_usage stats;
void pool_reset(void) {
    stats = (rf_usage){0};
    for (unsigned i = 0; i < RF_BLOCKS; i++) {
        blocks[i].id = 0;
        blocks[i].quarantined = false;
        blocks[i].head = 0;
        blocks[i].guard = 0;
        blocks[i].requested = 0;
    }
}
rf_usage rf_pool_stats(void) {
    return stats;
}
static bool intact(const block *b) {
    if (b->head != MARK || b->guard != MARK || b->requested > RF_BYTES) {
        return false;
    }
    for (size_t j = b->requested; j < RF_BYTES; j++) {
        if (b->bytes[j] != FILL) {
            return false;
        }
    }
    return true;
}
rf_status rf_alloc(size_t bytes, rf_id *token, void **data) {
    if (!k.active || k.stats.inhibited) {
        return RF_STATE;
    }
    if (!token || !data || !bytes || bytes > RF_BYTES) {
        return RF_INVALID;
    }
    for (unsigned i = 0; i < RF_BLOCKS; i++) {
        block *b = &blocks[i];
        if (b->id || b->quarantined) {
            continue;
        }
        rf_id id = next_id();
        if (!id) {
            return RF_RANGE;
        }
        for (size_t j = 0; j < RF_BYTES; j++) {
            b->bytes[j] = FILL;
        }
        for (size_t j = 0; j < bytes; j++) {
            b->bytes[j] = 0;
        }
        b->head = MARK;
        b->requested = (uint32_t)bytes;
        b->guard = MARK;
        b->id = id;
        stats.used++;
        if (stats.used > stats.peak) {
            stats.peak = stats.used;
        }
        *token = id;
        *data = b->bytes;
        return RF_OK;
    }
    increment(&stats.failures);
    return RF_FULL;
}
static block *locate(rf_id id) {
    if (k.active && id) {
        for (unsigned i = 0; i < RF_BLOCKS; i++) {
            if (blocks[i].id == id) {
                return &blocks[i];
            }
        }
    }
    return NULL;
}
rf_status rf_validate(rf_id id) {
    block *b = locate(id);
    if (!b) {
        return RF_STALE;
    }
    if (intact(b)) {
        return RF_OK;
    }
    b->quarantined = true;
    b->id = 0;
    stats.used--;
    stats.quarantined++;
    return RF_CORRUPT;
}
rf_status rf_release(rf_id id) {
    rf_status st = rf_validate(id);
    if (st != RF_OK) {
        return st;
    }
    block *b = locate(id);
    if (!b) {
        return RF_STALE;
    }
    b->id = 0;
    stats.used--;
    return RF_OK;
}
#ifdef RF_INJECTION
rf_status rf_damage_guard(rf_id id) {
    block *b = locate(id);
    if (!b) {
        return RF_STALE;
    }
    b->guard = 0;
    return RF_OK;
}
rf_status rf_damage_head(rf_id id) {
    block *b = locate(id);
    if (!b) {
        return RF_STALE;
    }
    b->head = 0;
    return RF_OK;
}
#endif
