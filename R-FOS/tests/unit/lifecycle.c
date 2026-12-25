#include "../check.h"
static unsigned calls;
static void run(void *p) {
    CHECK(p == &calls);
    ++calls;
    CHECK(rf_self() != 0);
    CHECK(rf_run(1) == RF_STATE);
    CHECK(rf_shutdown() == RF_STATE);
    CHECK(rf_delete(rf_self()) == RF_STATE);
    CHECK(rf_advance(1) == RF_STATE);
    CHECK(rf_sleep(0) == RF_RANGE);
}
int main(void) {
    rf_id a, b;
    rf_info info;
    CHECK(rf_create(0, run, &calls, &a) == RF_STATE);
    OK(rf_init());
    CHECK(rf_init() == RF_STATE);
    CHECK(rf_create(RF_LEVELS, run, NULL, &a) == RF_INVALID);
    OK(rf_create(4, run, &calls, &a));
    OK(rf_suspend(a));
    CHECK(rf_run(2) == RF_IDLE);
    OK(rf_resume(a));
    CHECK(rf_resume(a) == RF_STATE);
    OK(rf_create(5, run, &calls, &b));
    OK(rf_priority(b, 0));
    CHECK(rf_run(1) == RF_LIMIT);
    CHECK(rf_get(b, &info) == RF_STALE);
    OK(rf_get(a, &info));
    OK(rf_delete(a));
    for (unsigned i = 0; i < 2 * RF_TASKS; i++) {
        OK(rf_create(1, run, NULL, &b));
        CHECK(b != a);
        OK(rf_delete(b));
    }
    OK(rf_shutdown());
    CHECK(rf_create(0, run, NULL, &a) == RF_STATE);
    OK(rf_init());
    OK(rf_create(0, run, &calls, &b));
    CHECK(rf_delete(a) == RF_STALE);
    CHECK(rf_run(2) == RF_IDLE);
    CHECK(calls == 2);
    OK(rf_shutdown());
    DONE();
}
