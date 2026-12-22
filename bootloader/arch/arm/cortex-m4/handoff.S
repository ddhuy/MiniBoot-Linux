    .syntax unified
    .cpu cortex-m4
    .fpu softvfp
    .thumb

    .section .text.arch_handoff, "ax", %progbits
    .global arch_handoff
    .type arch_handoff, %function
    .thumb_func
arch_handoff:
    /* AAPCS32: r0 = initial MSP, r1 = Thumb entry, r2 = VTOR.
     * The caller has checked CPU context and quiesced interrupt sources.
     * Keep all arguments in registers; no stack frame is needed. */
    cpsid i
    movs r3, #0
    msr basepri, r3
    msr faultmask, r3
    msr control, r3
    isb sy

    /* Transfer vector ownership. Construct the MMIO address without
     * a literal-pool access. Direct SDRAM vectors were tested on target. */
    movw r3, #0xED08
    movt r3, #0xE000
    str r2, [r3]
    dsb sy
    isb sy

    /* A normal return via LR must not re-enter the old C caller.
     * Point LR at a local Thumb fail-stop loop before abandoning MSP. */
    adr.w r3, .Lhandoff_returned
    orr r3, r3, #1
    mov lr, r3

    /* Commit the stack switch and branch: no old-stack accesses. */
    msr msp, r0
    bx r1

.Lhandoff_returned:
    b .Lhandoff_returned

    .size arch_handoff, . - arch_handoff
