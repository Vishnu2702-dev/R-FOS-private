/*
 * R-FOS GR740 candidate port - SPARC V8 trap vector table DRAFT (UNVERIFIED).
 *
 * Status: source draft only. Not linked, not loaded and not executed. The
 * GR740 TRM, trap table base placement and the common trap entry save/restore
 * sequence have not been reviewed or tested.
 *
 * Each SPARC V8 trap table entry is four instructions (16 bytes). All 256
 * entries currently branch to the external symbol __rf_trap_entry, which a
 * future target BSP/HAL must provide. The BSP must ensure the branch is within
 * the SPARC V8 PC-relative displacement range and that the trap table resides
 * at the address programmed into TBR. No level masking, window handling,
 * floating-point ownership or deferred ISR work is implemented here.
 */
        .section .text.rf_trap_table, "ax"
        .align  4096
        .globl  __rf_trap_table
        .type   __rf_trap_table, #object
__rf_trap_table:
        .rept   256
        ba      __rf_trap_entry
        nop
        nop
        nop
        .endr
        .size   __rf_trap_table, . - __rf_trap_table
