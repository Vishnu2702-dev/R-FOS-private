#include "../check.h"
static void silent(void *p) {
    (void)p;
    OK(rf_sleep(100));
}
static void pulse(void *p) {
    (void)p;
    OK(rf_tick());
    OK(rf_beat());
    OK(rf_tick());
    OK(rf_tick());
    CHECK(false);
}
int main(void) {
    rf_id id;
    rf_record log;
    OK(rf_init());
    OK(rf_create(0, pulse, NULL, &id));
    OK(rf_monitor(id, 0, 2));
    CHECK(rf_run(8) == RF_TRIP);
    OK(rf_fault(0, &log));
    CHECK(log.cause == RF_HEARTBEAT && log.tick == 3);
    CHECK(rf_run(1) == RF_TRIP);
    OK(rf_shutdown());
    OK(rf_init());
    for (unsigned i = 0; i < RF_TASKS; i++) {
        OK(rf_create(2, silent, NULL, &id));
        OK(rf_monitor(id, 5, 5));
    }
    CHECK(rf_run(40) == RF_IDLE);
    CHECK(rf_advance(5) == RF_TRIP);
    CHECK(rf_metrics().lost == 2 * RF_TASKS - RF_RECORDS);
    OK(rf_fault(0, &log));
    CHECK(log.cause == RF_HEARTBEAT && log.task == id);
    OK(rf_fault(1, &log));
    CHECK(log.cause == RF_DEADLINE && log.tick == 5);
    CHECK(rf_fault(RF_RECORDS, &log) == RF_EMPTY);
    OK(rf_shutdown());
    const rf_cause causes[] = {RF_STACK, RF_MEMORY, RF_EXCEPTION};
    for (unsigned i = 0; i < 3; i++) {
        OK(rf_init());
        OK(rf_create(0, silent, NULL, &id));
        CHECK(rf_inject(causes[i], id) == RF_TRIP);
        CHECK(rf_run(2) == RF_TRIP);
        OK(rf_fault(0, &log));
        CHECK(log.cause == causes[i]);
        OK(rf_shutdown());
    }
    DONE();
}
