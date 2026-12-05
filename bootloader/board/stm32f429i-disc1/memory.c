/* Pin routing and timing baseline ported from my-stm32/stm32f429_lab4. */
#include "clock.h"
#include "memory.h"
#include "gpio.h"
#include "sdram.h"
#include "stm32f429/gpio.h"
#include "stm32f429/rcc.h"
#include <stddef.h>

struct sdram_pin { uint8_t port, pin; };
static const struct sdram_pin pins[] = {
    {GPIO_PORT_E,0}, {GPIO_PORT_E,1}, /* NBL0/1 */
    {GPIO_PORT_B,5}, {GPIO_PORT_B,6}, /* SDCKE1/SDNE1 */
    {GPIO_PORT_C,0},                /* SDNWE */
    {GPIO_PORT_D,0}, {GPIO_PORT_D,1}, {GPIO_PORT_D,8}, {GPIO_PORT_D,9},
    {GPIO_PORT_D,10}, {GPIO_PORT_D,14}, {GPIO_PORT_D,15},
    {GPIO_PORT_E,7}, {GPIO_PORT_E,8}, {GPIO_PORT_E,9}, {GPIO_PORT_E,10},
    {GPIO_PORT_E,11}, {GPIO_PORT_E,12}, {GPIO_PORT_E,13}, {GPIO_PORT_E,14},
    {GPIO_PORT_E,15},
    {GPIO_PORT_F,0}, {GPIO_PORT_F,1}, {GPIO_PORT_F,2}, {GPIO_PORT_F,3},
    {GPIO_PORT_F,4}, {GPIO_PORT_F,5}, {GPIO_PORT_F,11}, {GPIO_PORT_F,12},
    {GPIO_PORT_F,13}, {GPIO_PORT_F,14}, {GPIO_PORT_F,15},
    {GPIO_PORT_G,0}, {GPIO_PORT_G,1}, {GPIO_PORT_G,4}, {GPIO_PORT_G,5},
    {GPIO_PORT_G,8}, {GPIO_PORT_G,15}
};
_Static_assert(sizeof(pins) / sizeof(pins[0]) == 38U, "SDRAM pin count");

int memory_init(void)
{
    /* Fixed timing profile for IS42S16400J-7 at nominal 84 MHz SDCLK.
     * Recheck the actual chip marking, temperature grade and oscillator margin. */
    uint32_t hclk = clock_get_hclk_hz();
    if (hclk != 168000000U)
        return -1;
    const uint32_t gpio_gates = RCC_AHB1ENR_GPIOEN(GPIO_PORT_B) |
        RCC_AHB1ENR_GPIOEN(GPIO_PORT_C) | RCC_AHB1ENR_GPIOEN(GPIO_PORT_D) |
        RCC_AHB1ENR_GPIOEN(GPIO_PORT_E) | RCC_AHB1ENR_GPIOEN(GPIO_PORT_F) |
        RCC_AHB1ENR_GPIOEN(GPIO_PORT_G);
    RCC->AHB1ENR |= gpio_gates;
    if ((RCC->AHB1ENR & gpio_gates) != gpio_gates)
        return -2;
    for (size_t i = 0; i < sizeof(pins) / sizeof(pins[0]); ++i)
        if (!gpio_config_af(pins[i].port, pins[i].pin, GPIO_AF_FMC, 3U))
            return -3;
    RCC->AHB3ENR |= RCC_AHB3ENR_FMCEN;
    if ((RCC->AHB3ENR & RCC_AHB3ENR_FMCEN) == 0U)
        return -4;

    const struct sdram_config cfg = {
        .column_bits = 8U, .row_bits = 12U, .cas_latency = 3U,
        .read_pipe = 0U, .read_burst = true,
        .tmrd = 2U, .txsr = 7U, .tras = 4U, .trc = 7U,
        .twr = 2U, .trp = 3U, .trcd = 2U,
        /* 4096 rows / 64 ms; floor(84000*64/4096)-20 = 1292. */
        .refresh_count = (64U * ((hclk / 2U) / 1000U)) / 4096U - 20U,
        /* At least one NOP per loop, nominal >=1 ms after CLK_ENABLE. */
        .powerup_delay_loops = hclk / 1000U,
    };
    return sdram_init(&cfg);
}
