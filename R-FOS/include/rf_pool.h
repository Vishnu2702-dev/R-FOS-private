#ifndef RF_POOL_H
#define RF_POOL_H
#include "rfos.h"
#define RF_BLOCKS 64u
#define RF_BYTES 128u
typedef struct {
    unsigned used, peak, quarantined;
    uint64_t failures;
} rf_usage;
rf_status rf_alloc(size_t bytes, rf_id *token, void **data);
rf_status rf_release(rf_id token);
rf_status rf_validate(rf_id token);
rf_usage rf_pool_stats(void);
#ifdef RF_INJECTION
rf_status rf_damage_guard(rf_id token);
rf_status rf_damage_head(rf_id token);
#endif
#endif
