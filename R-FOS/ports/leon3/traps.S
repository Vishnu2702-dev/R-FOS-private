/*
 * R-FOS LEON3/QEMU trap table, common trap wrapper and trap frame.
 *
 * Model: task/scheduler code runs in CWP 0 with the flat-register ABI and
 * WIM=0.  A SPARC V8 trap allocates window 7; l1/l2 hold TPC/TNPC there.
 * The wrapper saves globals, PSR/Y, TPC/TNPC, and the overlapped incoming
 * registers (old window 0 outs), switches to the dedicated IRQ stack, calls
 * the flat C dispatcher, restores the interrupted register state and ICC,
 * and returns with the standard JMP %l1 / RETT %l2 sequence.
 *
 * This is a single-core emulator development mechanism.  It does not
 * implement window spill/fill, nested interrupts, FPU state, or hardware
 * GR740 trap handling.
 */
        .section .trap_table, "ax"
        .balign 4096
        .globl  __rf_trap_table
__rf_trap_table:
        .macro RF_TRAP_ENTRY target
        ba      \target
        nop
        nop
        nop
        .endm

        .rept 0x16
        RF_TRAP_ENTRY rf_trap_common
        .endr
        RF_TRAP_ENTRY rf_trap_common          /* 0x16: external interrupt 6 */
        .rept 0x69
        RF_TRAP_ENTRY rf_trap_common          /* 0x17..0x7F */
        .endr
        RF_TRAP_ENTRY rf_trap_common          /* 0x80: TA 0 software trap */
        .rept 0x7F
        RF_TRAP_ENTRY rf_trap_common          /* 0x81..0xFF */
        .endr

        .section .text, "ax"
        .globl  rf_trap_common
        .type   rf_trap_common, #function
rf_trap_common:
        /* Capture ICC-bearing PSR and Y before any operation can alter them. */
        rd      %psr, %l4
        rd      %y, %l5
        set     rf_trap_frame, %l3

        st      %g1, [%l3 + 0]
        st      %g2, [%l3 + 4]
        st      %g3, [%l3 + 8]
        st      %g4, [%l3 + 12]
        st      %g5, [%l3 + 16]
        st      %g6, [%l3 + 20]
        st      %g7, [%l3 + 24]
        st      %l4, [%l3 + 28]               /* interrupted PSR */
        st      %l5, [%l3 + 32]               /* interrupted Y */
        st      %l1, [%l3 + 36]               /* TPC */
        st      %l2, [%l3 + 40]               /* TNPC */
        rd      %tbr, %l4
        srl     %l4, 4, %l4
        and     %l4, 0xFF, %l4
        st      %l4, [%l3 + 44]               /* trap type */

        /* Window 7 ins overlap window 0 outs; save all of them explicitly. */
        st      %i0, [%l3 + 48]
        st      %i1, [%l3 + 52]
        st      %i2, [%l3 + 56]
        st      %i3, [%l3 + 60]
        st      %i4, [%l3 + 64]
        st      %i5, [%l3 + 68]
        st      %i6, [%l3 + 72]
        st      %i7, [%l3 + 76]

        /* Use the dedicated IRQ stack; reserve 64 bytes for C prologue saves. */
        set     __rf_irq_stack_top, %l4
        sub     %l4, 64, %l4
        mov     %l4, %sp

        ld      [%l3 + 44], %o0               /* trap type argument */
        call    rf_leon3_trap_dispatch
        nop

        set     rf_trap_frame, %l3

        /* Restore interrupted ICC while staying in window 7 with ET=0. */
        ld      [%l3 + 28], %l4
        andn    %l4, 0x3F, %l4                /* clear CWP[4:0] and ET */
        or      %l4, 7, %l4                   /* CWP = 7 for trap window */
        wr      %l4, %psr
        nop
        nop
        nop

        ld      [%l3 + 32], %l4
        wr      %l4, %y

        ld      [%l3 + 0], %g1
        ld      [%l3 + 4], %g2
        ld      [%l3 + 8], %g3
        ld      [%l3 + 12], %g4
        ld      [%l3 + 16], %g5
        ld      [%l3 + 20], %g6
        ld      [%l3 + 24], %g7

        ld      [%l3 + 48], %i0               /* restore window 0 outs */
        ld      [%l3 + 52], %i1
        ld      [%l3 + 56], %i2
        ld      [%l3 + 60], %i3
        ld      [%l3 + 64], %i4
        ld      [%l3 + 68], %i5
        ld      [%l3 + 72], %i6
        ld      [%l3 + 76], %i7

        ld      [%l3 + 36], %l1               /* TPC (dispatcher may adjust) */
        ld      [%l3 + 40], %l2               /* TNPC */
        jmp     %l1
        rett    %l2
        .size rf_trap_common, . - rf_trap_common

        .section .bss
        .balign 8
        .globl  rf_trap_frame
rf_trap_frame:
        .space  96
