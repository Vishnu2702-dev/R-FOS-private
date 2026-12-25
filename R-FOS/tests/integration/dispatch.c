#include "../check.h"
static unsigned order[12], count;
static void high(void *p) {
    (void)p;
    order[count++] = 1;
    OK(rf_sleep(1));
    order[count++] = 3;
}
static void low(void *p) {
    (void)p;
    volatile unsigned local = 41;
    rf_id id = rf_self();
    order[count++] = 2;
    OK(rf_tick());
    CHECK(local == 41 && id == rf_self());
    order[count++] = 4;
}
static void peer(void *p) {
    for (unsigned i = 0; i < 3; i++) {
        order[count++] = *(unsigned *)p;
        OK(rf_tick());
    }
}
int main(void) {
    rf_id h, l;
    OK(rf_init());
    OK(rf_create(5, low, NULL, &l));
    OK(rf_create(0, high, NULL, &h));
    CHECK(rf_run(3) == RF_LIMIT);
    rf_info info;
    OK(rf_get(l, &info));
    CHECK(info.ticks == 1 && info.max_slice == 1 && info.dispatches == 1);
    CHECK(rf_run(2) == RF_IDLE);
    CHECK(count == 4);
    for (unsigned i = 0; i < 4; i++) {
        CHECK(order[i] == i + 1);
    }
    unsigned a = 6, b = 7;
    OK(rf_create(2, peer, &a, &l));
    OK(rf_create(2, peer, &b, &h));
    CHECK(rf_run(10) == RF_IDLE);
    CHECK(count == 10);
    for (unsigned i = 4; i < 10; i++) {
        CHECK(order[i] == 6 + i % 2);
    }
    OK(rf_advance(3));
    rf_stats s = rf_metrics();
    CHECK(s.busy == 7 && s.idle == 3 && s.now == 10 && s.switches == 12);
    OK(rf_shutdown());
    DONE();
}
