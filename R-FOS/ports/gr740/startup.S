/*
 * R-FOS GR740 candidate port - reset entry DRAFT (UNVERIFIED).
 *
 * Status: source draft only. Not linked into any image, not executed on a
 * GR740 or simulator, and not reviewed against the GR740 TRM. The board BSP
 * owns reset controller configuration, SDRAM and cache bring-up, trap-table
 * base setup, watchdog and interrupt controller initialisation.
 *
 * Contract assumed when the BSP transfers control here:
 *   - CWP/S window state is valid for normal C ABI calls (S=0, ET=0)
 *   - at least one writable stack window is available at __rf_stack_top
 *   - __rf_stack_top and __rf_stack_limit are supplied by the BSP linker script
 *     with __rf_stack_limit < __rf_stack_top
 *   - rf_gr740_boot_main is supplied by the (unwritten) target HAL/BSP
 */
        .section .text.rf_reset, "ax"
        .globl  __rf_reset_entry
        .type   __rf_reset_entry, #function
__rf_reset_entry:
        sethi   %hi(__rf_stack_top), %l1
        or      %l1, %lo(__rf_stack_top), %l1
        mov     %l1, %sp
        sethi   %hi(__rf_stack_limit), %l0
        or      %l0, %lo(__rf_stack_limit), %l0
        cmp     %sp, %l0
        bleu    .Lrf_bad_stack
        nop
        call    rf_gr740_boot_main
        nop
.Lrf_halt:
        ba      .Lrf_halt
        nop
.Lrf_bad_stack:
        ba      .Lrf_halt
        nop
        .size   __rf_reset_entry, . - __rf_reset_entry
