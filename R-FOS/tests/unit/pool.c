#include "../check.h"
#include "rf_pool.h"
int main(void) {
    rf_id old, id;
    void *p;
    OK(rf_init());
    CHECK(rf_alloc(0, &id, &p) == RF_INVALID);
    OK(rf_alloc(RF_BYTES, &old, &p));
    CHECK((uintptr_t)p % _Alignof(max_align_t) == 0);
    ((unsigned char *)p)[0] = 7;
    OK(rf_release(old));
    OK(rf_alloc(1, &id, &p));
    CHECK(id != old && ((unsigned char *)p)[0] == 0);
    CHECK(rf_release(old) == RF_STALE);
    OK(rf_validate(id));
#ifdef RF_INJECTION
    /* Trailing guard corruption is detected and the block is quarantined. */
    OK(rf_damage_guard(id));
    CHECK(rf_release(id) == RF_CORRUPT);
    CHECK(rf_pool_stats().quarantined == 1 && rf_pool_stats().used == 0);
    /* Leading guard corruption is detected as well. */
    OK(rf_alloc(4, &id, &p));
    OK(rf_damage_head(id));
    CHECK(rf_validate(id) == RF_CORRUPT);
    CHECK(rf_pool_stats().quarantined == 2 && rf_pool_stats().used == 0);
    CHECK(rf_release(id) == RF_STALE);
    /* A write past the requested size but inside the fixed block is detected. */
    OK(rf_alloc(1, &id, &p));
    ((unsigned char *)p)[1] = 0x5a;
    CHECK(rf_release(id) == RF_CORRUPT);
    CHECK(rf_pool_stats().quarantined == 3 && rf_pool_stats().used == 0);
    /* Corrupted blocks are never handed out again. */
    for (unsigned i = 0; i < RF_BLOCKS - 3; i++) {
        OK(rf_alloc(1, &id, &p));
    }
    CHECK(rf_alloc(1, &id, &p) == RF_FULL);
#else
    OK(rf_release(id));
#endif
    OK(rf_shutdown());
    DONE();
}
