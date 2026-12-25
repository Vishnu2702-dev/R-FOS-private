#include "../check.h"
#include "rf_hal.h"
int main(void) {
    rf_store s = {0};
    uint8_t x = 42, y = 0;
    OK(rf_write(&s, RF_STORE_SIZE - 1, &x, 1));
    CHECK(rf_read(&s, 1, &y, SIZE_MAX) == RF_RANGE);
    CHECK(rf_write(&s, SIZE_MAX, &x, 2) == RF_RANGE);
    CHECK(rf_write(&s, RF_STORE_SIZE, &x, 1) == RF_RANGE);
    OK(rf_read(&s, RF_STORE_SIZE - 1, &y, 1));
    CHECK(x == y);
    DONE();
}
