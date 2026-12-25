/*
 * R-FOS LEON3/QEMU development startup.
 * Scope: QEMU leon3_generic SPARC V8 emulator only; not GR740 hardware boot
 * code and not a flight bootloader.  Compiled C uses the flat-register ABI
 * (-mflat), so CWP stays zero in task/scheduler code.  Trap entry rotates to
 * window 7 and RETT returns to window 0 (see traps.S).
 */
        .section .text.startup, "ax"
        .globl _start
        .type _start, #function
_start:
        /* Keep ET=0, clear PIL and force CWP=0 before establishing traps. */
        rd      %psr, %l0
        andn    %l0, 0xF3F, %l0
        wr      %l0, %psr
        nop
        nop
        nop

        /* Flat-register code never executes SAVE/RESTORE; all windows valid. */
        wr      %g0, %wim
        nop
        nop
        nop

        /* Install the 4 KiB aligned SPARC V8 trap table. */
        set     __rf_trap_table, %l1
        wr      %l1, %tbr
        nop

        /* Clear .bss (includes scheduler/IRQ stacks and the trap frame). */
        set     __bss_start, %l0
        set     __bss_end, %l1
        subcc   %l1, %l0, %l2
        be      2f
        nop
1:      st      %g0, [%l0]
        subcc   %l2, 4, %l2
        bne     1b
        add     %l0, 4, %l0
2:
        /* Reserve 64 bytes above the initial SP for the flat C prologue's
         * callee-saved register save area. */
        set     __rf_scheduler_stack_top, %sp
        sub     %sp, 64, %sp
        call    rf_leon3_boot_main
        nop
3:      ba      3b
        nop
        .size _start, . - _start

        .text
        .globl  rf_leon3_irq_enable
        .type   rf_leon3_irq_enable, #function
rf_leon3_irq_enable:
        rd      %psr, %g1
        or      %g1, 0x20, %g1
        wr      %g1, %psr
        nop
        nop
        nop
        jmp     %o7 + 8
        nop
        .size rf_leon3_irq_enable, . - rf_leon3_irq_enable

        .section .bss
        .balign 16
__rf_scheduler_stack_bottom:
        .space  16384
        .globl  __rf_scheduler_stack_top
__rf_scheduler_stack_top:
        .balign 16
__rf_irq_stack_bottom:
        .space  8192
        .globl  __rf_irq_stack_top
__rf_irq_stack_top:
