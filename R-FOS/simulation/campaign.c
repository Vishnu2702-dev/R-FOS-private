/* Simulated lower-priority traffic interrupted by a housekeeping release.
 * POSIX host adaptation of the upstream Windows scenario. Counter deltas
 * include host OS noise, call overhead and context handoff. No hardware
 * timing or WCET claim is made. */
#define _POSIX_C_SOURCE 200809L
#include "rf_hal.h"
#include "rf_ipc.h"
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <time.h>
#define SAMPLES 4096u
static uint64_t start, received[SAMPLES], round_trip[SAMPLES], work[SAMPLES];
static unsigned completed;
static rf_queue background;
static rf_store store;
static bool withhold;
static void require(bool ok) {
    if (!ok) {
        fputs("scenario invariant failed\n", stderr);
        exit(EXIT_FAILURE);
    }
}
static uint64_t stamp(void) {
    struct timespec ts;
    require(clock_gettime(CLOCK_MONOTONIC, &ts) == 0);
    return (uint64_t)ts.tv_sec * UINT64_C(1000000000) + (uint64_t)ts.tv_nsec;
}
static void housekeeping(void *arg) {
    (void)arg;
    for (unsigned i = 0; i < SAMPLES; i++) {
        uint32_t flags;
        require(rf_wait(1, true, 4, &flags) == RF_OK);
        uint64_t entry = stamp();
        received[i] = entry - start;
        uint8_t v = (uint8_t)(i % 256u);
        require(rf_write(&store, i, &v, 1) == RF_OK);
        require(rf_beat() == RF_OK);
        completed++;
        work[i] = stamp() - entry;
    }
}
static void traffic(void *arg) {
    (void)arg;
    for (unsigned i = 0; i < SAMPLES; i++) {
        unsigned source;
        require(rf_send(&background, &i, sizeof i) == RF_FULL);
        if (!withhold || i < 8) {
            require(rf_irq_raise(1) == RF_OK);
            start = stamp();
            require(rf_irq_service(&source) == RF_OK);
            round_trip[i] = stamp() - start;
            require(source == 1 && completed == i + 1);
        }
        require(rf_tick() == RF_OK);
    }
}
static int compare(const void *a, const void *b) {
    uint64_t x = *(const uint64_t *)a, y = *(const uint64_t *)b;
    return (x > y) - (x < y);
}
static void report(const char *name, uint64_t *data) {
    qsort(data, SAMPLES, sizeof data[0], compare);
    printf("%s  p50 %llu  p99 %llu  observed_max %llu ns\n", name,
           (unsigned long long)data[SAMPLES / 2],
           (unsigned long long)data[SAMPLES * 99 / 100],
           (unsigned long long)data[SAMPLES - 1]);
}
int main(int argc, char **argv) {
    if (argc > 2 || (argc == 2 && strcmp(argv[1], "--loss") != 0)) {
        return EXIT_FAILURE;
    }
    withhold = argc == 2;
    rf_id h, l;
    require(rf_init() == RF_OK);
    require(rf_queue_init(&background, RF_DEPTH) == RF_OK);
    for (unsigned i = 0; i < RF_DEPTH; i++) {
        require(rf_send(&background, &i, sizeof i) == RF_OK);
    }
    require(rf_create(0, housekeeping, NULL, &h) == RF_OK);
    require(rf_create(6, traffic, NULL, &l) == RF_OK);
    require(rf_irq_bind(1, 0, h, 1) == RF_OK);
    require(rf_monitor(h, 0, 3) == RF_OK);
    rf_status rc = rf_run(4 * SAMPLES);
    puts("R-FOS | POSIX HOST SIMULATION | synthetic queue full");
    if (withhold) {
        rf_record log;
        require(completed == 8 && rc == RF_TRIP && rf_fault(0, &log) == RF_OK && log.task == h &&
                log.cause == RF_HEARTBEAT && log.tick == 10);
        printf("Withheld IRQ after %u completions. Heartbeat expired at tick %llu. Dispatch "
               "inhibited.\n",
               completed, (unsigned long long)log.tick);
    } else {
        require(rc == RF_IDLE && completed == SAMPLES && rf_metrics().now == SAMPLES);
        for (unsigned i = 0; i < SAMPLES; i++) {
            require(store.bytes[i] == (uint8_t)(i % 256u));
        }
        printf("%u completions, %llu logical ticks, CLOCK_MONOTONIC nanoseconds\n", completed,
               (unsigned long long)rf_metrics().now);
        report("IRQ service to waiting task", received);
        report("Housekeeping body", work);
        report("IRQ service through return", round_trip);
        puts("Zero indicates unresolved duration. No hardware latency or WCET bound.");
    }
    require(rf_shutdown() == RF_OK);
    return EXIT_SUCCESS;
}
