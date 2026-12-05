#ifndef MINIBOOT_STM32F429_FMC_H
#define MINIBOOT_STM32F429_FMC_H
#include <stddef.h>
#include <stdint.h>

#define FMC_BASE UINT32_C(0xA0000000)
struct fmc_regs {
    uint32_t _unused[0x140U / 4U]; /* Other FMC banks, not accessed here. */
    volatile uint32_t SDCR[2];
    volatile uint32_t SDTR[2];
    volatile uint32_t SDCMR, SDRTR, SDSR;
};
#define FMC ((struct fmc_regs *)(uintptr_t)FMC_BASE)
_Static_assert(offsetof(struct fmc_regs, SDCR) == 0x140, "FMC SDCR");
_Static_assert(offsetof(struct fmc_regs, SDTR) == 0x148, "FMC SDTR");
_Static_assert(offsetof(struct fmc_regs, SDCMR) == 0x150, "FMC SDCMR");
_Static_assert(offsetof(struct fmc_regs, SDRTR) == 0x154, "FMC SDRTR");
_Static_assert(offsetof(struct fmc_regs, SDSR) == 0x158, "FMC SDSR");

#define FMC_SDCR_NC(bits)     (((bits) - 8U) << 0)
#define FMC_SDCR_NR(bits)     (((bits) - 11U) << 2)
#define FMC_SDCR_MWID_16      (1U << 4)
#define FMC_SDCR_NB_4         (1U << 6)
#define FMC_SDCR_CAS(c)       ((c) << 7)
#define FMC_SDCR_SDCLK_HCLK2  (2U << 10)
#define FMC_SDCR_RBURST       (1U << 12)
#define FMC_SDCR_RPIPE(c)     ((c) << 13)
#define FMC_SDCR_SHARED_MASK  (0x1FU << 10)
#define FMC_SDCR_GEOMETRY_MASK 0x3FFU /* Includes WP, which must be clear. */

/* Timings in cycles, not encoded field values; caller validates 1..16. */
#define FMC_SDTR_TMRD(c) (((c) - 1U) << 0)
#define FMC_SDTR_TXSR(c) (((c) - 1U) << 4)
#define FMC_SDTR_TRAS(c) (((c) - 1U) << 8)
#define FMC_SDTR_TRC(c)  (((c) - 1U) << 12)
#define FMC_SDTR_TWR(c)  (((c) - 1U) << 16)
#define FMC_SDTR_TRP(c)  (((c) - 1U) << 20)
#define FMC_SDTR_TRCD(c) (((c) - 1U) << 24)
#define FMC_SDTR_SHARED_MASK ((0xFU << 12) | (0xFU << 20))
#define FMC_SDTR_OTHER_MASK  (0x0FFFFFFFU & ~FMC_SDTR_SHARED_MASK)

#define FMC_CMD_CLK_ENABLE  1U
#define FMC_CMD_PALL        2U
#define FMC_CMD_AUTOREFRESH 3U
#define FMC_CMD_LOAD_MODE   4U
#define FMC_CMD_CTB2        (1U << 3)
#define FMC_SDCMR_NRFS(n)   (((n) - 1U) << 5)
#define FMC_SDCMR_MRD(v)    ((v) << 9)
#define FMC_SDRTR_COUNT(n)  ((n) << 1)
#define FMC_SDRTR_COUNT_MASK (0x1FFFU << 1)
#define FMC_SDRTR_REIE      (1U << 14)
#define FMC_SDSR_RE         (1U << 0)
#define FMC_SDSR_MODES2_MASK (3U << 3)
#define FMC_SDSR_BUSY       (1U << 5)
#endif
