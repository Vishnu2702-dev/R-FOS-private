#include "../check.h"
#include "rf_ipc.h"
/* Regression for equal-priority waiter ordering (defect RF-002).
 * Two tasks wait on one semaphore at equal priority. Waiter A arrives first in
 * slot 2; waiter B arrives later but occupies slot 1 after a helper is deleted.
 * The first give must reach A. The baseline selected by slot order and gave to
 * B first. */
static rf_id sem;
static unsigned acquired[4], acquired_count;
static void noop(void *arg) {
    (void)arg;
}
static void waiter(void *arg) {
    unsigned tag = *(unsigned *)arg;
    OK(rf_take(sem, 10));
    acquired[acquired_count++] = tag;
}
static void giver(void *arg) {
    (void)arg;
    for (unsigned i = 0; i < 2; i++) {
        OK(rf_give(sem));
        OK(rf_sleep(1)); /* let the woken waiter run and record its tag */
    }
}
int main(void) {
    rf_id hold0, hold1, waiter_a, waiter_b, giver_id;
    static unsigned tag_a = 1, tag_b = 2;
    OK(rf_init());
    OK(rf_sem(0, 2, &sem));
    OK(rf_create(1, noop, NULL, &hold0));
    OK(rf_suspend(hold0));
    OK(rf_create(1, noop, NULL, &hold1));
    OK(rf_suspend(hold1));
    OK(rf_create(2, waiter, &tag_a, &waiter_a)); /* slot 2 */
    OK(rf_create(2, waiter, &tag_b, &waiter_b)); /* placeholder, deleted below */
    OK(rf_delete(waiter_b));
    CHECK(rf_run(1) == RF_LIMIT); /* waiter A blocks first */
    OK(rf_delete(hold1));         /* free slot 1 for the later waiter B */
    OK(rf_create(2, waiter, &tag_b, &waiter_b)); /* now slot 1 */
    CHECK(rf_run(1) == RF_LIMIT); /* waiter B blocks second */
    OK(rf_create(0, giver, NULL, &giver_id));
    CHECK(rf_run(1) == RF_LIMIT); /* first give; giver sleeps */
    CHECK(rf_run(1) == RF_LIMIT); /* first woken waiter runs */
    CHECK(acquired_count == 1 && acquired[0] == 1);
    OK(rf_advance(1));
    CHECK(rf_run(1) == RF_LIMIT); /* second give */
    CHECK(rf_run(1) == RF_LIMIT); /* second waiter runs */
    CHECK(acquired_count == 2 && acquired[0] == 1 && acquired[1] == 2);
    OK(rf_shutdown());
    DONE();
}
