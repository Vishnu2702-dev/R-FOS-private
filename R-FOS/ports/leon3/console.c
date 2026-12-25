/* Polled UART console for the QEMU leon3_generic development BSP. */
#include "leon3.h"

static volatile uint8_t *const uart_data = (volatile uint8_t *)RF_LEON3_UART_BASE;

void rf_console_putc(char c) {
    *uart_data = (uint8_t)c;
}

void rf_console_puts(const char *text) {
    if (!text) {
        return;
    }
    while (*text) {
        rf_console_putc(*text++);
    }
}

void rf_console_u32(uint32_t value) {
    char digits[10];
    unsigned n = 0;
    if (!value) {
        rf_console_putc('0');
        return;
    }
    while (value) {
        digits[n++] = (char)('0' + (value % 10u));
        value /= 10u;
    }
    while (n) {
        rf_console_putc(digits[--n]);
    }
}

void rf_console_hex32_plain(uint32_t value) {
    static const char hex[] = "0123456789abcdef";
    for (unsigned shift = 32u; shift > 0u; shift -= 4u) {
        rf_console_putc(hex[(value >> (shift - 4u)) & 0xFu]);
    }
}

void rf_console_hex32(uint32_t value) {
    rf_console_puts("0x");
    rf_console_hex32_plain(value);
}
