#include "../check.h"
#include "rf_ipc.h"
static rf_id job, m;
static unsigned state;
static void waiting(void *arg) {
    (void)arg;
    uint32_t bits = 0;
    CHECK(rf_wait(1, true, 3, &bits) == RF_TIMEOUT);
    OK(rf_wait(1, true, 0, &bits));
    CHECK(bits == 1);
    state++;
}
static void owner(void *arg) {
    (void)arg;
    OK(rf_lock(m, 0));
    OK(rf_yield());
    OK(rf_unlock(m));
}
static void waiter(void *arg) {
    (void)arg;
    OK(rf_lock(m, 8));
    OK(rf_unlock(m));
}
int main(void) {
    rf_id token, t;
    rf_info info;
    OK(rf_init());
    OK(rf_create(4, waiting, NULL, &job));
    OK(rf_timer(job, 1, 3, 0, &token));
    CHECK(rf_run(2) == RF_IDLE);
    OK(rf_advance(3));
    CHECK(rf_run(2) == RF_IDLE && state == 1);
    OK(rf_create(4, waiting, NULL, &job));
    OK(rf_timer(job, 1, 3, 3, &token));
    OK(rf_delete(job));
    CHECK(rf_cancel(token) == RF_STALE);
    OK(rf_mutex(&m));
    OK(rf_create(6, owner, NULL, &job));
    CHECK(rf_run(1) == RF_LIMIT);
    OK(rf_create(2, waiter, NULL, &t));
    CHECK(rf_run(1) == RF_LIMIT);
    OK(rf_priority(t, 0));
    OK(rf_get(job, &info));
    CHECK(info.effective == 0);
    OK(rf_delete(t));
    OK(rf_get(job, &info));
    CHECK(info.effective == 6);
    CHECK(rf_run(2) == RF_IDLE);
    OK(rf_destroy(m));
    for (unsigned i = 0; i < RF_OBJECTS; i++) {
        OK(rf_sem(0, 1, &t));
    }
    CHECK(rf_mutex(&m) == RF_FULL);
    OK(rf_shutdown());
    DONE();
}
