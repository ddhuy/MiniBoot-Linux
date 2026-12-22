#ifndef MINIBOOT_HANDOFF_H
#define MINIBOOT_HANDOFF_H

#include <stdint.h>

/**
 * Transfer execution to a validated, loaded bare-metal payload.
 *
 * Caller must have passed the image and CPU preflight and prepared the
 * interrupt environment (including peripheral/DMA quiescence as needed).
 * Requires privileged Thread mode with CONTROL == 0, PRIMASK == 1,
 * BASEPRI == 0 and FAULTMASK == 0. The loaded image must remain stable.
 * initial_msp is the aligned Stage 2 stack top; entry_addr is the odd
 * Thumb reset vector; vector_base is the supported, aligned vector base.
 * Clocks, FMC and executable MPU mapping must already be configured.
 *
 * AAPCS32: r0 = initial_msp, r1 = entry_addr, r2 = vector_base.
 * No return to the caller. Stage 2 inherits masked configurable
 * exceptions and owns subsequent C runtime initialization.
 * NMI and HardFault remain possible during the transition.
 */
void arch_handoff(uint32_t initial_msp,
                  uint32_t entry_addr,
                  uint32_t vector_base) __attribute__((noreturn));

#endif /* MINIBOOT_HANDOFF_H */
