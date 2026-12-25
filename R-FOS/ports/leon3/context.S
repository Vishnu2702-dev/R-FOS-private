/*
 * Flat-register cooperative context switch for the LEON3/QEMU port.
 * Signature (flat C ABI): void rf_leon3_switch(rf_switch_ctx *from, to)
 *
 * Only callee-saved registers plus SP and the resume PC are saved or restored.
 * Caller-saved g/o registers and condition codes are not live across a normal
 * C function call, and the C caller already preserves values it needs across
 * a call.  Offsets are asserted in port.c.
 */
        .section .text, "ax"
        .globl  rf_leon3_switch
        .type   rf_leon3_switch, #function
rf_leon3_switch:
        mov     %o0, %g1                      /* from */
        mov     %o1, %g2                      /* to */

        st      %sp, [%g1 + 0]
        add     %o7, 8, %g3                   /* instruction after call */
        st      %g3, [%g1 + 4]
        st      %o7, [%g1 + 8]

        std     %l0, [%g1 + 16]
        std     %l2, [%g1 + 24]
        std     %l4, [%g1 + 32]
        std     %l6, [%g1 + 40]
        std     %i0, [%g1 + 48]
        std     %i2, [%g1 + 56]
        std     %i4, [%g1 + 64]
        std     %i6, [%g1 + 72]

        ld      [%g2 + 4], %g3                /* resume PC */
        ld      [%g2 + 8], %o7
        ldd     [%g2 + 16], %l0
        ldd     [%g2 + 24], %l2
        ldd     [%g2 + 32], %l4
        ldd     [%g2 + 40], %l6
        ldd     [%g2 + 48], %i0
        ldd     [%g2 + 56], %i2
        ldd     [%g2 + 64], %i4
        ldd     [%g2 + 72], %i6
        ld      [%g2 + 0], %g4
        mov     %g4, %sp

        jmp     %g3
        nop
        .size rf_leon3_switch, . - rf_leon3_switch
