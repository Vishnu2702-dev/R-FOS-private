/*
 * R-FOS LEON3/QEMU development board support and boot entry.
 *
 * Scope: QEMU leon3_generic emulator only.  This file is not a GR740 or
 * flight BSP, does not implement pre-emptive scheduling, and does not use
 * target hardware addresses from a GR740 manual.  The register map here is
 * the QEMU leon3_generic machine model.
 */
#include "leon3.h"

#define RF_LEON3_IRQMP_PENDING   (RF_LEON3_IRQMP_BASE + 0x004u)
#define RF_LEON3_IRQMP_CPU0_MASK (RF_LEON3_IRQMP_BASE + 0x040u)
#define RF_LEON3_TIMER_SCALER    (RF_LEON3_TIMER_BASE + 0x004u)
#define RF_LEON3_TIMER0_RELOAD   (RF_LEON3_TIMER_BASE + 0x014u)
#define RF_LEON3_TIMER0_CONFIG   (RF_LEON3_TIMER_BASE + 0x018u)

static inline void mmio_write32(uintptr_t address, uint32_t value) {
    *(volatile uint32_t *)address = value;
}

volatile uint32_t rf_timer_irq_count;
volatile uint32_t rf_swi_count;
volatile uint32_t rf_unexpected_trap_count;

void rf_leon3_halt(void) {
    for (;;) {
#ifdef __sparc__
        __asm__ volatile("nop");
#endif
    }
}

void rf_leon3_task_returned(void) {
    rf_console_puts("[FATAL] task returned outside context switch\n");
    rf_leon3_halt();
}

static void report_trap(const char *label, uint32_t tt) {
    rf_console_puts(label);
    rf_console_puts(" tt=");
    rf_console_hex32(tt);
    rf_console_puts(" tpc=");
    rf_console_hex32(rf_trap_frame.tpc);
    rf_console_puts(" tnpc=");
    rf_console_hex32(rf_trap_frame.tnpc);
    rf_console_puts(" psr=");
    rf_console_hex32(rf_trap_frame.psr);
    rf_console_puts(" irqmp_pending=");
    rf_console_hex32(*(volatile uint32_t *)RF_LEON3_IRQMP_PENDING);
    rf_console_puts("\n");
}

void rf_leon3_trap_dispatch(uint32_t tt) {
    if (tt == 0x16u) {
        /* GPTimer0 external interrupt on IRQ6.  QEMU IRQMP clears its pending
         * bit on trap acknowledgment; clear the timer latch and reload. */
        mmio_write32(RF_LEON3_TIMER0_CONFIG, 0x1Fu);
        rf_timer_irq_count++;
        return;
    }
    if (tt == 0x80u) {
        rf_swi_count++;
        rf_trap_frame.tpc += 4u;
        rf_trap_frame.tnpc += 4u;
        return;
    }
    rf_unexpected_trap_count++;
    report_trap("[TRAP] unexpected", tt);
    rf_leon3_halt();
}

void rf_leon3_timer_start(void) {
    /* 40 MHz CPU clock / (39 + 1) = 1 MHz timer clock; reload 999 gives a
     * nominal ~1 ms period.  This is an emulator convenience, not calibrated
     * spacecraft time. */
    mmio_write32(RF_LEON3_TIMER_SCALER, 39u);
    mmio_write32(RF_LEON3_TIMER0_RELOAD, RF_LEON3_TIMER0_RELOAD_VAL);
    mmio_write32(RF_LEON3_TIMER0_CONFIG, 0x0Fu); /* ENABLE|RESTART|LOAD|INT_ENABLE */
    mmio_write32(RF_LEON3_IRQMP_CPU0_MASK, RF_LEON3_IRQMP_TIMER0_MASK);
}

void rf_leon3_boot_main(void) {
    rf_console_puts("\nR-FOS LEON3/QEMU development boot image\n");
    rf_console_puts("scope: QEMU leon3_generic emulator only; NOT GR740 hardware; NOT flight\n");
    rf_console_puts("port: cooperative flat-register SPARC V8 context switch (development)\n");

    rf_leon3_timer_start();
    rf_leon3_irq_enable();
    rf_leon3_selftest();
    rf_leon3_halt();
}
