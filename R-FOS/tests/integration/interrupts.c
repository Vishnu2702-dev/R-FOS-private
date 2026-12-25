#include "../check.h"
#include "rf_hal.h"
static void listener(void *p) {
    (void)p;
    uint32_t b;
    OK(rf_wait(3, true, 1, &b));
    CHECK(b == 3);
}
int main(void) {
    rf_id t;
    unsigned source;
    OK(rf_init());
    OK(rf_create(0, listener, NULL, &t));
    CHECK(rf_run(2) == RF_IDLE);
    CHECK(rf_irq_raise(2) == RF_INVALID);
    OK(rf_irq_bind(2, 4, t, 1));
    OK(rf_irq_bind(4, 0, t, 2));
    OK(rf_irq_raise(2));
    OK(rf_irq_raise(4));
    CHECK(rf_irq_raise(2) == RF_BUSY);
    OK(rf_irq_service(&source));
    CHECK(source == 4);
    OK(rf_irq_service(&source));
    CHECK(source == 2);
    CHECK(rf_irq_service(&source) == RF_EMPTY);
    CHECK(rf_run(2) == RF_IDLE);
    OK(rf_irq_raise(2));
    CHECK(rf_irq_service(&source) == RF_STALE);
    OK(rf_shutdown());
    DONE();
}
