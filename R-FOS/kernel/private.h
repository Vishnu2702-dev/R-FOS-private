#ifndef RF_PRIVATE_H
#define RF_PRIVATE_H
#include "rfos.h"

typedef enum { W_NONE, W_FLAGS, W_MUTEX, W_SEM } wait_kind;
typedef struct {
    rf_info info;
    rf_entry entry;
    void *arg;
    uint64_t wake, deadline, heartbeat, expiry;
    uint64_t wait_seq;
    uint32_t bits, mask;
    bool all;
    wait_kind wait;
    void *object, *held;
    rf_status result;
} task;
typedef struct {
    bool active;
    rf_stats stats;
    task tasks[RF_TASKS];
    task *current;
    unsigned cursor[RF_LEVELS];
    rf_record log[RF_RECORDS];
    unsigned next, records;
    uint64_t wait_clock;
} kernel;
extern kernel k;
bool port_begin(void);
bool port_end(void);
bool port_create(unsigned index, void (*start)(void));
void port_delete(unsigned index);
void port_enter(unsigned index);
void port_leave(void);
rf_id next_id(void);
task *lookup(rf_id id);
void park(rf_state state);
void reschedule(void);
void trip(task *t, rf_cause cause);
void monitor_check(void);
void timers_reset(void);
void timers_due(void);
void timers_detach(rf_id id);
void signal_bits(task *t, uint32_t flags);
void recompute(void);
void irq_reset(void);
void sync_reset(void);
void pool_reset(void);
static inline void increment(uint64_t *counter) {
    if (*counter != UINT64_MAX) {
        ++*counter;
    }
}
#endif
