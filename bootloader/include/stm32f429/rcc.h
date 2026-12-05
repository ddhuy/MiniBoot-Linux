#ifndef MINIBOOT_STM32F429_RCC_H
#define MINIBOOT_STM32F429_RCC_H

#include <stddef.h>
#include <stdint.h>

/* STM32F429 RCC on AHB1; see RM0090, RCC register map. */
#define RCC_BASE UINT32_C(0x40023800)

/* Initial clock-control registers only, not the complete RCC block.
 * Extend in register-offset order, preserving any reserved gaps.
 * Volatile members ensure each access reaches the peripheral.
 */
struct rcc_regs {
    volatile uint32_t CR;       /* 0x00: oscillator control/status */
    volatile uint32_t PLLCFGR;  /* 0x04: main PLL configuration */
    volatile uint32_t CFGR;     /* 0x08: clock selection and prescalers */
    volatile uint32_t CIR;      /* 0x0C: clock interrupts */

    uint32_t _unused0[8];       /* 0x10 - 0x2C: unmodeled registers */
    volatile uint32_t AHB1ENR;  /* 0x30 */
    volatile uint32_t AHB2ENR;  /* 0x34 */
    volatile uint32_t AHB3ENR;  /* 0x38 */
    uint32_t _unused1;          /* 0x3C */

    volatile uint32_t APB1ENR;  /* 0x40 */

};

#define RCC ((struct rcc_regs *)(uintptr_t)RCC_BASE)

/* CR masks needed for the HSI enable/ready exercise.
 * HSION is writable; HSIRDY is a hardware-controlled status bit.
 */
#define RCC_CR_HSION     (1U << 0)
#define RCC_CR_HSIRDY    (1U << 1)

#define RCC_CR_HSEON     (1U << 16)
#define RCC_CR_HSERDY    (1U << 17)

#define RCC_CR_PLLON     (1U << 24)
#define RCC_CR_PLLRDY    (1U << 25)

/* SYSCLK source selection: writable SW[1:0] requests HSI, HSE or PLL.
 * Read-only SWS[3:2] reports the source actually in use; poll it after
 * changing SW to confirm that the clock switch has completed.
 * Use the masks to isolate each field while preserving other CFGR bits.
 */
#define RCC_CFGR_SW_MASK    (3U << 0)
#define RCC_CFGR_SW_HSI     (0U << 0)
#define RCC_CFGR_SW_HSE     (1U << 0)
#define RCC_CFGR_SW_PLL     (2U << 0)

#define RCC_CFGR_SWS_MASK   (3U << 2)
#define RCC_CFGR_SWS_HSI    (0U << 2)
#define RCC_CFGR_SWS_HSE    (1U << 2)
#define RCC_CFGR_SWS_PLL    (2U << 2)

/* PLL input divider */
#define RCC_PLLCFGR_PLLM_MASK  (0x3FU << 0)
#define RCC_PLLCFGR_PLLM(n)    (((uint32_t)(n) << 0) & RCC_PLLCFGR_PLLM_MASK)
#define RCC_PLLCFGR_PLLM_16    RCC_PLLCFGR_PLLM(16U)

/* PLL multiplication factor */
#define RCC_PLLCFGR_PLLN_MASK  (0x1FFU << 6)
#define RCC_PLLCFGR_PLLN(n)    (((uint32_t)(n) << 6) & RCC_PLLCFGR_PLLN_MASK)
#define RCC_PLLCFGR_PLLN_336   RCC_PLLCFGR_PLLN(336U)

/* Main PLL output divider */
#define RCC_PLLCFGR_PLLP_MASK  (3U << 16)
#define RCC_PLLCFGR_PLLP_DIV2  (0U << 16)
#define RCC_PLLCFGR_PLLP_DIV4  (1U << 16)
#define RCC_PLLCFGR_PLLP_DIV6  (2U << 16)
#define RCC_PLLCFGR_PLLP_DIV8  (3U << 16)

/* PLL clock source */
#define RCC_PLLCFGR_PLLSRC_MASK (1U << 22)
#define RCC_PLLCFGR_PLLSRC_HSI  (0U << 22)
#define RCC_PLLCFGR_PLLSRC_HSE  (1U << 22)

#define RCC_PLLCFGR_PLLQ_MASK  (0xFU << 24)
#define RCC_PLLCFGR_PLLQ(n)    (((uint32_t)(n) << 24) & RCC_PLLCFGR_PLLQ_MASK)
#define RCC_PLLCFGR_PLLQ_7     RCC_PLLCFGR_PLLQ(7)

/* masks for checking the auxiliary PLLs */
#define RCC_CR_PLLI2SON   (1U << 26)
#define RCC_CR_PLLI2SRDY  (1U << 27)

#define RCC_CR_PLLSAION   (1U << 28)
#define RCC_CR_PLLSAIRDY  (1U << 29)

/* AHB prescaler */
#define RCC_CFGR_HPRE_MASK   (0xFU << 4)
#define RCC_CFGR_HPRE_DIV1   (0x0U << 4)
#define RCC_CFGR_HPRE_DIV2   (0x8U << 4)
#define RCC_CFGR_HPRE_DIV4   (0x9U << 4)

/* APB1 prescaler */
#define RCC_CFGR_PPRE1_MASK  (7U << 10)
#define RCC_CFGR_PPRE1_DIV1  (0U << 10)
#define RCC_CFGR_PPRE1_DIV2  (4U << 10)
#define RCC_CFGR_PPRE1_DIV4  (5U << 10)
#define RCC_CFGR_PPRE1_DIV8  (6U << 10)

/* APB2 prescaler */
#define RCC_CFGR_PPRE2_MASK  (7U << 13)
#define RCC_CFGR_PPRE2_DIV1  (0U << 13)
#define RCC_CFGR_PPRE2_DIV2  (4U << 13)
#define RCC_CFGR_PPRE2_DIV4  (5U << 13)
#define RCC_CFGR_PPRE2_DIV8  (6U << 13)

/* AHB peripheral gates */
#define RCC_AHB1ENR_GPIOEN(port) (1U << (port)) /* port A=0 ... K=10 */
#define RCC_AHB3ENR_FMCEN       (1U << 0)

/* APB1 */
#define RCC_APB1ENR_PWREN (1U << 28)

_Static_assert(offsetof(struct rcc_regs, CR) == 0x00, "RCC CR offset");
_Static_assert(offsetof(struct rcc_regs, PLLCFGR) == 0x04, "RCC PLLCFGR offset");
_Static_assert(offsetof(struct rcc_regs, CFGR) == 0x08, "RCC CFGR offset");
_Static_assert(offsetof(struct rcc_regs, CIR) == 0x0C, "RCC CIR offset");
_Static_assert(offsetof(struct rcc_regs, AHB1ENR) == 0x30, "RCC AHB1ENR offset");
_Static_assert(offsetof(struct rcc_regs, AHB2ENR) == 0x34, "RCC AHB2ENR offset");
_Static_assert(offsetof(struct rcc_regs, AHB3ENR) == 0x38, "RCC AHB3ENR offset");
_Static_assert(offsetof(struct rcc_regs, APB1ENR) == 0x40, "RCC APB1ENR offset");
_Static_assert(sizeof(struct rcc_regs) == 0x44, "RCC prefix size");

#endif
