#include "../check.h"
#include "rf_ipc.h"
#include "rf_pool.h"
static uint32_t count[RF_TASKS];
static void worker(void *p) {
    uint32_t *n = p;
    for (;;) {
        (*n)++;
        OK(rf_tick());
    }
}
int main(void) {
    rf_id handles[RF_BLOCKS], t, timer;
    void *ptr;
    rf_queue q;
    size_t size;
    unsigned value;
    OK(rf_init());
    for (unsigned i = 0; i < RF_BLOCKS; i++) {
        OK(rf_alloc(RF_BYTES, &handles[i], &ptr));
    }
    CHECK(rf_alloc(1, &t, &ptr) == RF_FULL);
    CHECK(rf_pool_stats().peak == RF_BLOCKS && rf_pool_stats().failures == 1);
    for (unsigned i = 0; i < RF_BLOCKS; i++) {
        OK(rf_release(handles[i]));
    }
    OK(rf_queue_init(&q, RF_DEPTH));
    for (unsigned n = 0; n < 1024; n++) {
        for (unsigned i = 0; i < RF_DEPTH; i++) {
            OK(rf_send(&q, &i, sizeof i));
        }
        CHECK(rf_send(&q, &n, sizeof n) == RF_FULL);
        for (unsigned i = 0; i < RF_DEPTH; i++) {
            OK(rf_receive(&q, &value, sizeof value, &size));
            CHECK(size == sizeof value && value == i);
        }
    }
    for (unsigned i = 0; i < RF_TASKS; i++) {
        OK(rf_create(3, worker, &count[i], &t));
    }
    CHECK(rf_create(3, worker, NULL, &t) == RF_FULL);
    for (unsigned i = 0; i < RF_TIMERS; i++) {
        OK(rf_timer(t, 1, 1, 17, &timer));
    }
    CHECK(rf_timer(t, 1, 1, 1, &timer) == RF_FULL);
    CHECK(rf_run(RF_TASKS * 4096u) == RF_LIMIT);
    for (unsigned i = 0; i < RF_TASKS; i++) {
        CHECK(count[i] == 4096u);
    }
    CHECK(rf_metrics().busy == RF_TASKS * 4096u);
    OK(rf_shutdown());
    for (unsigned i = 0; i < 128; i++) {
        OK(rf_init());
        CHECK(!rf_metrics().inhibited);
        OK(rf_create(1, worker, count, &t));
        CHECK(rf_inject(RF_EXCEPTION, t) == RF_TRIP);
        OK(rf_shutdown());
    }
    puts("32 tasks x 4096 turns, 16 active timers, 32768 FIFO transfers, 64 blocks, 128 reset "
         "cycles");
    DONE();
}
