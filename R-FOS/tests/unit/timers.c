#include "../check.h"
static unsigned calls;
static void waiter(void *p) {
    (void)p;
    uint32_t bits;
    for (unsigned i = 0; i < 3; i++) {
        OK(rf_wait(3, false, 20, &bits));
        CHECK(bits == (i == 2 ? 2u : 1u));
        ++calls;
    }
}
int main(void) {
    rf_id t, a, b;
    uint64_t missed;
    OK(rf_init());
    OK(rf_create(0, waiter, NULL, &t));
    OK(rf_timer(t, 1, 5, 5, &a));
    OK(rf_timer(t, 2, 16, 0, &b));
    CHECK(rf_run(4) == RF_IDLE);
    OK(rf_advance(12));
    CHECK(rf_run(4) == RF_IDLE && calls == 1);
    OK(rf_overruns(a, &missed));
    CHECK(missed == 1);
    OK(rf_advance(3));
    CHECK(rf_run(4) == RF_IDLE && calls == 2);
    OK(rf_cancel(a));
    CHECK(rf_cancel(a) == RF_STALE);
    OK(rf_advance(1));
    CHECK(rf_run(4) == RF_IDLE && calls == 3);
    CHECK(rf_cancel(b) == RF_STALE);
    OK(rf_advance(UINT64_MAX - 17));
    OK(rf_create(0, waiter, NULL, &t));
    CHECK(rf_timer(t, 1, 2, 0, &a) == RF_RANGE);
    OK(rf_timer(t, 1, 1, 1, &a));
    OK(rf_advance(1));
    CHECK(rf_advance(1) == RF_RANGE && rf_metrics().now == UINT64_MAX);
    CHECK(rf_cancel(a) == RF_STALE);
    OK(rf_shutdown());
    DONE();
}
