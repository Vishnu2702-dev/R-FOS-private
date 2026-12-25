#ifndef RF_IPC_H
#define RF_IPC_H
#include "rfos.h"
#define RF_OBJECTS 16u
#define RF_DEPTH 32u
#define RF_PAYLOAD 128u
typedef struct {
    uint8_t data[RF_DEPTH][RF_PAYLOAD];
    size_t lengths[RF_DEPTH];
    size_t head, used, capacity;
} rf_queue;
rf_status rf_queue_init(rf_queue *q, size_t depth);
rf_status rf_send(rf_queue *q, const void *src, size_t n);
rf_status rf_receive(rf_queue *q, void *dst, size_t capacity, size_t *actual);
rf_status rf_sem(unsigned initial, unsigned maximum, rf_id *out);
rf_status rf_take(rf_id semaphore, uint64_t timeout);
rf_status rf_give(rf_id semaphore);
rf_status rf_mutex(rf_id *out);
rf_status rf_lock(rf_id mutex, uint64_t timeout);
rf_status rf_unlock(rf_id mutex);
rf_status rf_destroy(rf_id id);
#endif
