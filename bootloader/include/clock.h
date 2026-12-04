#ifndef MINIBOOT_CLOCK_H
#define MINIBOOT_CLOCK_H


#include <stdint.h>


/**
 * Clock initialization must be called once during
 * early boot after C runtime initialization.
 *
 * Clock getters return nominal configured frequencies.
 * Use them only after clock_init() succeeds.
 */
int clock_init(void);

/**
 * 
 */
uint32_t clock_get_sysclk_hz(void);

/**
 * 
 */
uint32_t clock_get_hclk_hz(void);

/**
 * 
 */
uint32_t clock_get_pclk1_hz(void);

/**
 * 
 */
uint32_t clock_get_pclk2_hz(void);

#endif
