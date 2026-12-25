#include "../check.h"
#include "rf_ipc.h"
static rf_id lock, low_id;
static unsigned stage;
static void low(void *p) {
    (void)p;
    OK(rf_lock(lock, 0));
    CHECK(rf_lock(lock, 1) == RF_STATE);
    CHECK(rf_sleep(1) == RF_STATE);
    OK(rf_yield());
    rf_info info;
    OK(rf_get(rf_self(), &info));
    CHECK(info.effective == 0);
    stage = 1;
    OK(rf_unlock(lock));
    CHECK(stage == 3);
    OK(rf_get(rf_self(), &info));
    CHECK(info.effective == 6);
    stage = 4;
}
static void high(void *p) {
    (void)p;
    CHECK(rf_unlock(lock) == RF_OWNER);
    OK(rf_lock(lock, 8));
    CHECK(stage == 1);
    stage = 2;
    OK(rf_unlock(lock));
}
static void medium(void *p) {
    (void)p;
    CHECK(stage == 2);
    stage = 3;
}
static void expire(void *p) {
    (void)p;
    CHECK(rf_lock(lock, 1) == RF_TIMEOUT);
}
static void abandon(void *p) {
    (void)p;
    OK(rf_lock(lock, 0));
}
int main(void) {
    rf_id t;
    rf_info info;
    OK(rf_init());
    OK(rf_mutex(&lock));
    OK(rf_create(6, low, NULL, &low_id));
    CHECK(rf_run(1) == RF_LIMIT);
    CHECK(rf_delete(low_id) == RF_BUSY);
    OK(rf_create(1, expire, NULL, &t));
    CHECK(rf_run(1) == RF_LIMIT);
    OK(rf_get(low_id, &info));
    CHECK(info.effective == 1);
    OK(rf_advance(1));
    OK(rf_get(low_id, &info));
    CHECK(info.effective == 6);
    CHECK(rf_run(1) == RF_LIMIT);
    OK(rf_create(0, high, NULL, &t));
    OK(rf_create(2, medium, NULL, &t));
    CHECK(rf_run(12) == RF_IDLE && stage == 4);
    OK(rf_create(0, abandon, NULL, &t));
    CHECK(rf_run(2) == RF_TRIP);
    rf_record r;
    OK(rf_fault(0, &r));
    CHECK(r.cause == RF_OWNER_EXIT);
    OK(rf_shutdown());
    DONE();
}
