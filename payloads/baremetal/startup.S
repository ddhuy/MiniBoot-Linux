    .syntax unified
    .cpu cortex-m4
    .fpu softvfp
    .thumb


/**
 * Stage 2 vector table.
 *
 * The linker places .isr_vector at the SDRAM base.
 * Stage 1 reads the first two entries during
 * software handoff:
 *
 *   word 0 -> initial MSP
 *   word 1 -> Thumb entry point
 *
 * VTOR is configured to reference this table
 * for subsequent exception dispatch.
 */
    .section .isr_vector, "a", %progbits
    .balign 512
    .global vector_table
vector_table:
    .word   __estack
    .word   reset_handler
    .word   nmi_handler
    .word   hardfault_handler
    .word   memmanage_handler
    .word   busfault_handler
    .word   usagefault_handler
    .word   0
    .word   0
    .word   0
    .word   0
    .word   svc_handler
    .word   debugmon_handler
    .word   0
    .word   pendsv_handler
    .word   systick_handler

    /* STM32F429 IRQs 0..90; IRQ 79 is reserved.
     * Replace used slots with named handlers before enabling interrupts. */
    .rept   79
    .word   default_handler
    .endr
    .word   0
    .rept   11
    .word   default_handler
    .endr


/**
 * Reset handler: build the C environment, then call main().
 * The symbols come from linker.ld.
 */
    .section .text.reset_handler, "ax", %progbits
    .global reset_handler
    .type   reset_handler, %function
    .thumb_func
reset_handler:
    ldr sp, =__estack /* set stack pointer */

/* SCB->VTOR = vector_table */
    ldr r0, =0xE000ED08
    ldr r1, =vector_table
    str r1, [r0]

    dsb
    isb

/* Zero fill the bss segment. */
    ldr r2, =__sbss
    ldr r4, =__ebss
    movs r3, #0
    b _loop_fill_bss

_fill_zero:
    str r3, [r2]
    adds r2, r2, #4

_loop_fill_bss:
    cmp r2, r4
    bcc _fill_zero

/* Call the application's entry point.*/
    bl main
/* Reset has no caller to return to if main exits. */
.Lmain_returned:
    b .Lmain_returned


/* Unexpected exception: park here so the debugger shows where we are */
    .section .text.default_handler, "ax", %progbits
    .type   default_handler, %function
    .thumb_func
default_handler:
    b       default_handler

/* Weak aliases: defining a handler with the same name in C overrides one */
    .macro  weak_handler name
    .weak   \name
    .thumb_set \name, default_handler
    .endm

    weak_handler nmi_handler
    weak_handler hardfault_handler
    weak_handler memmanage_handler
    weak_handler busfault_handler
    weak_handler usagefault_handler
    weak_handler svc_handler
    weak_handler debugmon_handler
    weak_handler pendsv_handler
    weak_handler systick_handler
