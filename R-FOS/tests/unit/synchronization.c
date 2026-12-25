#include "../check.h"
#include "rf_ipc.h"
static rf_id a, b;
static unsigned state;
static void wait_task(void *p) {
    (void)p;
    OK(rf_take(a, 0));
    OK(rf_take(a, 0));
    CHECK(rf_take(a, 0) == RF_BUSY);
    OK(rf_take(b, 2));
    state = 1;
    CHECK(rf_take(b, 2) == RF_TIMEOUT);
    state = 2;
}
int main(void) {
    rf_id t;
    OK(rf_init());
    OK(rf_sem(0, 1, &b));
    OK(rf_sem(2, 2, &a));
    CHECK(rf_give(a) == RF_FULL);
    OK(rf_create(0, wait_task, NULL, &t));
    CHECK(rf_run(2) == RF_IDLE);
    CHECK(rf_destroy(b) == RF_BUSY);
    OK(rf_give(b));
    CHECK(rf_run(2) == RF_IDLE && state == 1);
    OK(rf_advance(2));
    CHECK(rf_run(2) == RF_IDLE && state == 2);
    OK(rf_give(b));
    CHECK(rf_give(b) == RF_FULL);
    OK(rf_destroy(b));
    CHECK(rf_give(b) == RF_STALE);
    OK(rf_shutdown());
    DONE();
}
