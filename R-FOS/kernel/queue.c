#include "rf_ipc.h"
static bool valid(const rf_queue *q) {
    return q && q->capacity && q->capacity <= RF_DEPTH && q->used <= q->capacity &&
           q->head < q->capacity;
}
rf_status rf_queue_init(rf_queue *q, size_t depth) {
    if (!q || !depth || depth > RF_DEPTH) {
        return RF_INVALID;
    }
    q->head = 0;
    q->used = 0;
    q->capacity = depth;
    return RF_OK;
}
rf_status rf_send(rf_queue *q, const void *src, size_t n) {
    if (!src || !n || n > RF_PAYLOAD || !valid(q)) {
        return RF_INVALID;
    }
    if (q->used == q->capacity) {
        return RF_FULL;
    }
    size_t pos = (q->head + q->used) % q->capacity;
    const unsigned char *bytes = src;
    for (size_t i = 0; i < n; i++) {
        q->data[pos][i] = bytes[i];
    }
    q->lengths[pos] = n;
    q->used++;
    return RF_OK;
}
rf_status rf_receive(rf_queue *q, void *dst, size_t capacity, size_t *actual) {
    if (!valid(q) || !dst || !actual) {
        return RF_INVALID;
    }
    if (!q->used) {
        return RF_EMPTY;
    }
    size_t n = q->lengths[q->head];
    if (!n || n > RF_PAYLOAD) {
        return RF_CORRUPT;
    }
    if (n > capacity) {
        return RF_RANGE;
    }
    unsigned char *bytes = dst;
    for (size_t i = 0; i < n; i++) {
        bytes[i] = q->data[q->head][i];
    }
    *actual = n;
    q->head = (q->head + 1u) % q->capacity;
    q->used--;
    return RF_OK;
}
