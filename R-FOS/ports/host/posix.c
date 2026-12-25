/* Portable POSIX host context port for R-FOS (host simulation only).
 * One OS thread per simulated task; only one task thread runs at a time.
 * This is a host simulation mechanism, not a target port and not evidence of
 * asynchronous preemption. */
#define _POSIX_C_SOURCE 200809L
#include "private.h"

#include <pthread.h>
#include <stdlib.h>

typedef enum { SLOT_FREE = 0, SLOT_NEW, SLOT_RUNNING, SLOT_YIELDED, SLOT_DONE } slot_state;

typedef struct {
    pthread_t thread;
    pthread_cond_t wake;
    void (*start)(void);
    slot_state state;
    bool created;
} slot_t;

static pthread_mutex_t g_lock = PTHREAD_MUTEX_INITIALIZER;
static pthread_cond_t g_sched;
static slot_t g_slots[RF_TASKS];
static bool g_active;
static _Thread_local unsigned g_tls_index;
static _Thread_local bool g_tls_valid;

static void *task_main(void *arg)
{
    unsigned idx = (unsigned)(uintptr_t)arg;
    g_tls_index = idx;
    g_tls_valid = true;
    pthread_mutex_lock(&g_lock);
    while (g_slots[idx].state == SLOT_NEW) {
        pthread_cond_wait(&g_slots[idx].wake, &g_lock);
    }
    if (g_slots[idx].state == SLOT_DONE) {
        pthread_mutex_unlock(&g_lock);
        return NULL;
    }
    void (*start)(void) = g_slots[idx].start;
    pthread_mutex_unlock(&g_lock);
    start();
    pthread_mutex_lock(&g_lock);
    g_slots[idx].state = SLOT_DONE;
    pthread_cond_signal(&g_sched);
    pthread_mutex_unlock(&g_lock);
    return NULL;
}

bool port_begin(void)
{
    if (g_active) {
        return false;
    }
    if (pthread_cond_init(&g_sched, NULL) != 0) {
        return false;
    }
    for (unsigned i = 0; i < RF_TASKS; ++i) {
        g_slots[i] = (slot_t){0};
        if (pthread_cond_init(&g_slots[i].wake, NULL) != 0) {
            return false;
        }
        g_slots[i].state = SLOT_FREE;
    }
    g_active = true;
    return true;
}

bool port_end(void)
{
    pthread_mutex_lock(&g_lock);
    for (unsigned i = 0; i < RF_TASKS; ++i) {
        if (g_slots[i].created) {
            pthread_mutex_unlock(&g_lock);
            return false;
        }
    }
    g_active = false;
    pthread_mutex_unlock(&g_lock);
    for (unsigned i = 0; i < RF_TASKS; ++i) {
        pthread_cond_destroy(&g_slots[i].wake);
    }
    pthread_cond_destroy(&g_sched);
    return true;
}

bool port_create(unsigned index, void (*start)(void))
{
    if (index >= RF_TASKS || !start) {
        return false;
    }
    pthread_mutex_lock(&g_lock);
    if (g_slots[index].created) {
        pthread_mutex_unlock(&g_lock);
        return false;
    }
    g_slots[index].start = start;
    g_slots[index].state = SLOT_NEW;
    pthread_mutex_unlock(&g_lock);
    pthread_attr_t attr;
    if (pthread_attr_init(&attr) != 0) {
        return false;
    }
    (void)pthread_attr_setstacksize(&attr, 1024u * 1024u);
    int rc = pthread_create(&g_slots[index].thread, &attr, task_main,
                            (void *)(uintptr_t)index);
    pthread_attr_destroy(&attr);
    if (rc != 0) {
        return false;
    }
    pthread_mutex_lock(&g_lock);
    g_slots[index].created = true;
    pthread_mutex_unlock(&g_lock);
    return true;
}

void port_delete(unsigned index)
{
    if (index >= RF_TASKS) {
        return;
    }
    pthread_t thread;
    bool join = false;
    pthread_mutex_lock(&g_lock);
    if (g_slots[index].created) {
        /* A task thread is parked in port_leave (YIELDED) or has not started (NEW).
         * Resume it with DONE so port_leave exits the thread instead of returning. */
        if (g_slots[index].state == SLOT_YIELDED || g_slots[index].state == SLOT_NEW) {
            g_slots[index].state = SLOT_DONE;
            pthread_cond_signal(&g_slots[index].wake);
        }
        thread = g_slots[index].thread;
        join = true;
    }
    pthread_mutex_unlock(&g_lock);
    if (join) {
        (void)pthread_join(thread, NULL);
        pthread_mutex_lock(&g_lock);
        g_slots[index].created = false;
        g_slots[index].state = SLOT_FREE;
        pthread_mutex_unlock(&g_lock);
    }
}

void port_enter(unsigned index)
{
    pthread_mutex_lock(&g_lock);
    g_slots[index].state = SLOT_RUNNING;
    pthread_cond_signal(&g_slots[index].wake);
    while (g_slots[index].state == SLOT_RUNNING) {
        pthread_cond_wait(&g_sched, &g_lock);
    }
    pthread_mutex_unlock(&g_lock);
}

void port_leave(void)
{
    if (!g_tls_valid) {
        return;
    }
    unsigned idx = g_tls_index;
    pthread_mutex_lock(&g_lock);
    g_slots[idx].state = SLOT_YIELDED;
    pthread_cond_signal(&g_sched);
    while (g_slots[idx].state == SLOT_YIELDED) {
        pthread_cond_wait(&g_slots[idx].wake, &g_lock);
    }
    slot_state st = g_slots[idx].state;
    pthread_mutex_unlock(&g_lock);
    if (st == SLOT_DONE) {
        pthread_exit(NULL);
    }
}
