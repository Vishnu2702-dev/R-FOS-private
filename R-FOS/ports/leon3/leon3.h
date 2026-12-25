#ifndef RF_LEON3_H
#define RF_LEON3_H

#include <stdint.h>

/* QEMU leon3_generic development machine register addresses and constants. */
#define RF_LEON3_UART_BASE         0x80000100u
#define RF_LEON3_IRQMP_BASE        0x80000200u
#define RF_LEON3_TIMER_BASE        0x80000300u
#define RF_LEON3_TIMER0_IRQ        6u
#define RF_LEON3_IRQMP_TIMER0_MASK (1u << RF_LEON3_TIMER0_IRQ)
#define RF_LEON3_TIMER0_RELOAD_VAL 999u /* ~1 ms nominal at 1 MHz timer clock; uncalibrated */

struct rf_trap_frame {
    uint32_t g[7];
    uint32_t psr;
    uint32_t y;
    uint32_t tpc;
    uint32_t tnpc;
    uint32_t tt;
    uint32_t i[8];
    uint32_t reserved[4];
};

extern volatile struct rf_trap_frame rf_trap_frame;
extern volatile uint32_t rf_timer_irq_count;
extern volatile uint32_t rf_swi_count;
extern volatile uint32_t rf_unexpected_trap_count;

void rf_console_putc(char c);
void rf_console_puts(const char *text);
void rf_console_u32(uint32_t value);
void rf_console_hex32(uint32_t value);
void rf_console_hex32_plain(uint32_t value);
void rf_leon3_boot_main(void);
void rf_leon3_selftest(void);
void rf_leon3_halt(void) __attribute__((noreturn));
void rf_leon3_timer_start(void);
void rf_leon3_irq_enable(void);
void rf_leon3_trap_dispatch(uint32_t tt);
uint32_t rf_leon3_test_syscall_trap(uint32_t value);
uint32_t rf_leon3_test_pending_irq_icc(void);

#endif
