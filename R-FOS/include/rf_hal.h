#ifndef RF_HAL_H
#define RF_HAL_H
#include "rfos.h"
#define RF_STORE_SIZE 4096u
typedef struct {
    uint8_t bytes[RF_STORE_SIZE];
} rf_store;
rf_status rf_read(const rf_store *store, size_t pos, void *dst, size_t count);
rf_status rf_write(rf_store *store, size_t pos, const void *src, size_t count);
rf_status rf_irq_bind(unsigned source, uint8_t priority, rf_id id, uint32_t mask);
rf_status rf_irq_raise(unsigned source);
rf_status rf_irq_service(unsigned *source);
#endif
