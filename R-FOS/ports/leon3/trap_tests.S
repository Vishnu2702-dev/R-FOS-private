/*
 * Emulator-only trap/ICC probes called by the LEON3/QEMU boot self-test.
 * These are test support, not kernel primitives.
 */
        .section .text, "ax"

/*
 * uint32_t rf_leon3_test_syscall_trap(uint32_t value)
 * Executes TA 0.  The C dispatcher advances the saved TPC/TNPC by one
 * instruction for TT=0x80.  The value in o2 must survive the trap round-trip.
 */
        .globl  rf_leon3_test_syscall_trap
        .type   rf_leon3_test_syscall_trap, #function
rf_leon3_test_syscall_trap:
        mov     %o0, %o2
        ta      0
        mov     %o2, %o0
        jmp     %o7 + 8
        nop
        .size rf_leon3_test_syscall_trap, . - rf_leon3_test_syscall_trap

/*
 * uint32_t rf_leon3_test_pending_irq_icc(void)
 * Disable ET, wait for a pending IRQ (IRQMP bit 6), set ICC Z=1, re-enable
 * ET, then branch on Z.  The interrupt must preserve ICC across the trap for
 * the branch to succeed.  Returns 1 on success and 0 otherwise.  ET is left
 * enabled in both paths.
 */
        .globl  rf_leon3_test_pending_irq_icc
        .type   rf_leon3_test_pending_irq_icc, #function
rf_leon3_test_pending_irq_icc:
        rd      %psr, %g1
        andn    %g1, 0x20, %g2
        wr      %g2, %psr
        nop
        nop
        nop

        sethi   %hi(0x80000204), %g3
        or      %g3, %lo(0x80000204), %g3
1:      ld      [%g3], %g4
        and     %g4, 0x40, %g4
        cmp     %g4, 0
        be      1b
        nop

        mov     1, %g4
        cmp     %g4, 1                        /* ICC Z = 1 */
        rd      %psr, %g5                     /* capture Z=1 while ET=0 */
        or      %g5, 0x20, %g5                /* request ET=1 with Z=1 in PSR */
        wr      %g5, %psr
        nop
        nop
        nop
        be      2f
        nop
        mov     0, %o0
        jmp     %o7 + 8
        nop
2:      mov     1, %o0
        jmp     %o7 + 8
        nop
        .size rf_leon3_test_pending_irq_icc, . - rf_leon3_test_pending_irq_icc
