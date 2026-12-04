#include "clock.h"
#include "stm32f429/flash.h"
#include "stm32f429/pwr.h"
#include "stm32f429/rcc.h"


#define CLOCK_POLL_LIMIT      1000U
#define CLOCK_POLL_PLL_LIMIT  1000000U


/**
 * 
 */
struct clock_rates {
    uint32_t sysclk;
    uint32_t hclk;
    uint32_t pclk1;
    uint32_t pclk2;
};

static struct clock_rates rates;


/**
 * Initialize board clocks during early boot.
 *
 * Must be called before initializing timing-dependent
 * peripherals such as UART and SDRAM.
 *
 * Returns 0 on success, negative on failure.
 */
int clock_init(void)
{
    uint32_t timeout;

    /*
     * Enable HSI.
     * Wait for HSIRDY with a timeout.
     */
    RCC->CR |= RCC_CR_HSION;

    timeout = CLOCK_POLL_LIMIT;
    while ( (RCC->CR & RCC_CR_HSIRDY) != RCC_CR_HSIRDY )
    {
        if (timeout == 0)
            return -1;
        timeout--;
    }

    /*
     * Select HSI as SYSCLK.
     * Wait until SWS indicates HSI.
     */
    RCC->CFGR = (RCC->CFGR & ~RCC_CFGR_SW_MASK) | RCC_CFGR_SW_HSI;

    timeout = CLOCK_POLL_LIMIT;
    while ( (RCC->CFGR & RCC_CFGR_SWS_MASK) != RCC_CFGR_SWS_HSI )
    {
        if (timeout == 0)
            return -2;
        timeout--;
    }

    /*
     * Configure the bus prescalers:
     *
     * HPRE  = /1
     * PPRE1 = /4
     * PPRE2 = /2
     */
    uint32_t mask = RCC_CFGR_HPRE_MASK | RCC_CFGR_PPRE1_MASK | RCC_CFGR_PPRE2_MASK;
    uint32_t value = RCC_CFGR_HPRE_DIV1 | RCC_CFGR_PPRE1_DIV4 | RCC_CFGR_PPRE2_DIV2;
    RCC->CFGR = (RCC->CFGR & ~mask) | value;

    if ( (RCC->CFGR & mask) != value )
        return -3;

    /*
     * Enable the PWR peripheral clock.
     * Perform a clock enable readback.
     */
    RCC->APB1ENR |= RCC_APB1ENR_PWREN;
    (void) RCC->APB1ENR;

    /* Verify the main PLL is disabled */
    uint32_t pll_active_mask =
        RCC_CR_PLLON |
        RCC_CR_PLLRDY |
        RCC_CR_PLLI2SON |
        RCC_CR_PLLI2SRDY |
        RCC_CR_PLLSAION |
        RCC_CR_PLLSAIRDY;

    if ( (RCC->CR & pll_active_mask) != 0U )
        return -4;

    /*
     * Program voltage scaling to Scale 1.
     */
    PWR->CR = (PWR->CR & ~PWR_CR_VOS_MASK) | PWR_CR_VOS_SCALE1;

    /*
     * Verify the programmed VOS field.
     *
     * Do not wait for VOSRDY yet.
     * The PLL is still disabled.
     */
    if ( (PWR->CR & PWR_CR_VOS_MASK) != PWR_CR_VOS_SCALE1 )
        return -5;

    /*
     * Configure Flash latency to 5 WS.
     * Verify LATENCY using register readback.
     */
    FLASH->ACR = (FLASH->ACR & ~FLASH_ACR_LATENCY_MASK) | FLASH_ACR_LATENCY_5WS;

    if ( (FLASH->ACR & FLASH_ACR_LATENCY_MASK) != FLASH_ACR_LATENCY_5WS )
        return -6;

    /*
     * Enable prefetch, instruction cache
     *     and data cache.
     */
    FLASH->ACR |= (FLASH_ACR_PRFTEN | FLASH_ACR_ICEN | FLASH_ACR_DCEN);

    /* Configure PLLCFGR */
    uint32_t pll_mask = (RCC_PLLCFGR_PLLM_MASK | RCC_PLLCFGR_PLLN_MASK | 
        RCC_PLLCFGR_PLLP_MASK | RCC_PLLCFGR_PLLQ_MASK | RCC_PLLCFGR_PLLSRC_MASK);
    uint32_t pll_value = (RCC_PLLCFGR_PLLM_16 | RCC_PLLCFGR_PLLN_336 | 
        RCC_PLLCFGR_PLLP_DIV2 | RCC_PLLCFGR_PLLQ_7 | RCC_PLLCFGR_PLLSRC_HSI);
    RCC->PLLCFGR = (RCC->PLLCFGR & ~pll_mask) | pll_value;

    /* Verify the programmed PLL configuration. */
    if ((RCC->PLLCFGR & pll_mask) != pll_value)
        return -7;

    /* Enable PLL */
    RCC->CR |= RCC_CR_PLLON;
    
    /*
     * Wait for PLLRDY.
     * Return an error if the polling budget expires.
     */
    timeout = CLOCK_POLL_PLL_LIMIT;
    while ( (RCC->CR & RCC_CR_PLLRDY) != RCC_CR_PLLRDY )
    {
        if (timeout == 0)
            return -8;
        timeout--;
    }

    /*
     * Wait for VOSRDY.
     * Return an error if the polling budget expires.
     */
    timeout = CLOCK_POLL_PLL_LIMIT;
    while ( (PWR->CSR & PWR_CSR_VOSRDY) != PWR_CSR_VOSRDY )
    {
        if (timeout == 0)
            return -9;
        timeout--;
    }

    /*
     *
     */
    RCC->CFGR = (RCC->CFGR & ~RCC_CFGR_SW_MASK) | RCC_CFGR_SW_PLL;

    timeout = CLOCK_POLL_PLL_LIMIT;
    while ((RCC->CFGR & RCC_CFGR_SWS_MASK) != RCC_CFGR_SWS_PLL)
    {
        if (timeout == 0U)
            return -10;

        timeout--;
    }

    /* Store current clock rates */
    rates.sysclk = 168000000U;
    rates.hclk   = 168000000U;
    rates.pclk1  = 42000000U;
    rates.pclk2  = 84000000U;

    /*
     * Return success.
     */
    return 0;
}

/**
 * 
 */
uint32_t clock_get_sysclk_hz(void)
{
    return rates.sysclk;
}

/**
 * 
 */
uint32_t clock_get_hclk_hz(void)
{
    return rates.hclk;
}

/**
 * 
 */
uint32_t clock_get_pclk1_hz(void)
{
    return rates.pclk1;
}

/**
 * 
 */
uint32_t clock_get_pclk2_hz(void)
{
    return rates.pclk2;
}
