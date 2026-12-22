#ifndef MINIBOOT_BOOT_H
#define MINIBOOT_BOOT_H

struct image_info;

enum boot_error
{
    BOOT_OK               =  0,
    BOOT_ERR_ARGUMENT     = -1,
    BOOT_ERR_TYPE         = -2,
    BOOT_ERR_LOAD_ADDR    = -3,
    BOOT_ERR_SIZE         = -4,
    BOOT_ERR_MSP          = -5,
    BOOT_ERR_ENTRY        = -6,
    BOOT_ERR_CONTEXT      = -7,
    BOOT_ERR_CONTROL      = -8,
    BOOT_ERR_VECTOR       = -9,
    BOOT_ERR_NVIC_LAYOUT  = -10,
    BOOT_ERR_IRQ_STATE    = -11
};

/**
 * Check basic bare-metal handoff prerequisites without changing CPU
 * configuration or payload memory.
 *
 * Caller must have successfully validated and loaded the image, and
 * provide readable, stable metadata outside the loaded image. SDRAM
 * must be initialized, accessible and executable; metadata and loaded
 * bytes must remain stable until handoff.
 *
 * BOOT_OK does not imply that interrupts are quiescent or that the
 * entire payload has been reverified. No execution transfer occurs.
 */
int boot_check_baremetal(const struct image_info *info);

/**
 * Prepare the Cortex-M4 interrupt environment after successful preflight.
 * Caller must be privileged Thread mode using MSP, with Stage 1 peripheral
 * interrupt sources and DMA already quiescent. The current reset-based
 * MiniBoot path does not start such sources (FMC refresh remains running).
 *
 * On success: PRIMASK=1, BASEPRI=FAULTMASK=0, SysTick stopped,
 * external IRQs disabled and pending bits cleared, SysTick/PendSV not pending.
 * Does not change MSP, VTOR, clock, FMC or MPU configuration.
 * After masking begins, failure may leave partially prepared state;
 * caller must fail-stop, not resume ordinary interrupt-driven execution.
 * NMI and HardFault remain possible; pending-state checks are snapshots.
 */
int boot_prepare_interrupts(void);

/**
 * Boot an independently linked bare-metal payload.
 *
 * Caller must have successfully validated and loaded
 * the image. Required peripheral interrupt sources
 * and DMA transfers must already be quiescent.
 *
 * Returns a negative boot error on preparation failure.
 * On success, transfers execution and never returns.
 *
 * Failure may leave interrupts masked or partially
 * prepared. Caller must fail-stop.
 */
int boot_baremetal(const struct image_info *info);

#endif /* MINIBOOT_BOOT_H */
