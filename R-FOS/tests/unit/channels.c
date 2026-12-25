#include "../check.h"
#include "rf_ipc.h"
int main(void) {
    rf_queue q;
    unsigned x = 1, y = 2, z = 3;
    size_t n = 99;
    CHECK(rf_queue_init(&q, 0) == RF_INVALID);
    OK(rf_queue_init(&q, 1));
    OK(rf_send(&q, &x, sizeof x));
    CHECK(rf_send(&q, &y, sizeof y) == RF_FULL);
    CHECK(rf_receive(&q, &z, 1, &n) == RF_RANGE && z == 3 && n == 99);
    OK(rf_receive(&q, &z, sizeof z, &n));
    CHECK(z == 1 && n == sizeof x);
    CHECK(rf_receive(&q, &z, sizeof z, &n) == RF_EMPTY);
    OK(rf_queue_init(&q, 2));
    OK(rf_send(&q, &x, sizeof x));
    OK(rf_send(&q, &y, sizeof y));
    OK(rf_receive(&q, &z, sizeof z, &n));
    CHECK(z == 1);
    OK(rf_send(&q, &x, sizeof x));
    OK(rf_receive(&q, &z, sizeof z, &n));
    CHECK(z == 2);
    q.lengths[q.head] = SIZE_MAX;
    CHECK(rf_receive(&q, &z, sizeof z, &n) == RF_CORRUPT);
    q.head = SIZE_MAX;
    CHECK(rf_send(&q, &x, sizeof x) == RF_INVALID);
    DONE();
}
