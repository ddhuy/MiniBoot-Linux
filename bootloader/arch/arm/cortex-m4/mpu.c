/* Adapted from old Lab 4 MPU helpers. No MSP/VTOR changes or handoff. */
#include "mpu.h"
#include "memory_map.h"
#include <stddef.h>

struct mpu_regs {
    volatile uint32_t TYPE, CTRL, RNR, RBAR, RASR;
};
#define MPU ((struct mpu_regs *)(uintptr_t)0xE000ED90U)
#define MPU_CTRL_ENABLE     (1U << 0)
#define MPU_CTRL_PRIVDEFENA (1U << 2)
#define MPU_RASR_ENABLE     (1U << 0)
#define MPU_RASR_SIZE_8M    (22U << 1) /* 2^(22+1) bytes */
#define MPU_RASR_TEX_NORMAL (1U << 19) /* TEX=001,C=0,B=0, Normal non-cacheable */
#define MPU_RASR_AP_FULL    (3U << 24)
_Static_assert(offsetof(struct mpu_regs, RASR) == 0x10, "MPU RASR offset");
_Static_assert(MB_SDRAM_SIZE == (1U << 23), "MPU size must match SDRAM");

static void barriers(void) { __asm volatile("dsb\n\tisb" ::: "memory"); }

int mpu_configure_sdram(void)
{
    if ((MPU->CTRL & MPU_CTRL_ENABLE) != 0U) return -1;
    uint32_t regions = (MPU->TYPE >> 8) & 0xFFU;
    if (regions == 0U || regions > 16U) return -2;
    barriers();
    /* Only during initial boot: remove stale disabled-MPU region settings. */
    for (uint32_t r = 0; r < regions; ++r) {
        MPU->RNR = r;
        MPU->RASR = 0U;
    }
    const uint32_t rasr = MPU_RASR_AP_FULL | MPU_RASR_TEX_NORMAL |
                          MPU_RASR_SIZE_8M | MPU_RASR_ENABLE; /* XN clear */
    MPU->RNR = 0U;
    MPU->RBAR = MB_SDRAM_BASE;
    MPU->RASR = rasr;
    if ((MPU->RBAR & 0xFFFFFFE0U) != MB_SDRAM_BASE || MPU->RASR != rasr)
        return -3;
    barriers();
    MPU->CTRL = MPU_CTRL_ENABLE | MPU_CTRL_PRIVDEFENA;
    barriers();
    if ((MPU->CTRL & 7U) != (MPU_CTRL_ENABLE | MPU_CTRL_PRIVDEFENA))
        return -4;
    return 0;
}
