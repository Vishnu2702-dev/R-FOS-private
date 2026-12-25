#include "../check.h"
static unsigned state;
static rf_id receiver;
static void consume(void *p) {
    (void)p;
    uint32_t got = 0;
    CHECK(rf_wait(1, false, 0, &got) == RF_EMPTY);
    OK(rf_wait(3, true, 5, &got));
    CHECK(got == 3);
    state = 1;
    OK(rf_wait(12, false, 0, &got));
    CHECK(got == 4);
    CHECK(rf_wait(2, false, 2, &got) == RF_TIMEOUT);
    state = 2;
}
static void publish(void *p) {
    (void)p;
    OK(rf_notify(receiver, 1));
    CHECK(!state);
    OK(rf_notify(receiver, 6));
    CHECK(state == 1);
}
int main(void) {
    rf_id t;
    OK(rf_init());
    OK(rf_create(0, consume, NULL, &receiver));
    OK(rf_create(2, publish, NULL, &t));
    CHECK(rf_run(8) == RF_IDLE && state == 1);
    OK(rf_advance(2));
    CHECK(rf_run(8) == RF_IDLE && state == 2);
    CHECK(rf_notify(receiver, 1) == RF_STALE);
    OK(rf_shutdown());
    DONE();
}
