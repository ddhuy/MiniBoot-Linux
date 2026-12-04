#ifndef MINIBOOT_STM32F429_PWR_H
#define MINIBOOT_STM32F429_PWR_H

#include <stdint.h>
#include <stddef.h>

#define PWR_BASE UINT32_C(0x40007000)

struct pwr_regs {
    volatile uint32_t CR;       /* 0x00: power control */
    volatile uint32_t CSR;      /* 0x04: power control/status */
};

#define PWR ((struct pwr_regs *)(uintptr_t)PWR_BASE)

#define PWR_CR_VOS_MASK   (UINT32_C(0x3) << 14)
#define PWR_CR_VOS_SCALE1 (UINT32_C(0x3) << 14)
#define PWR_CR_VOS_SCALE2 (UINT32_C(0x2) << 14)
#define PWR_CR_VOS_SCALE3 (UINT32_C(0x1) << 14)

#define PWR_CSR_VOSRDY (UINT32_C(1) << 14)

_Static_assert(offsetof(struct pwr_regs, CR) == 0x00, "PWR CR offset");
_Static_assert(offsetof(struct pwr_regs, CSR) == 0x04, "PWR CSR offset");
_Static_assert(sizeof(struct pwr_regs) == 0x08, "PWR register block size");

#endif
