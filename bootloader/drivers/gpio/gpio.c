#include "gpio.h"
#include "stm32f429/gpio.h"

bool gpio_config_af(uint32_t port, uint32_t pin, uint32_t af, uint32_t speed)
{
    if (port > 10U || pin > 15U || af > 15U || speed > 3U)
        return false;
    struct gpio_regs *gpio = GPIO(port);
    uint32_t shift = pin * 2U;
    uint32_t mask = 3U << shift;
    uint32_t af_shift = (pin & 7U) * 4U;
    uint32_t af_mask = 15U << af_shift;
    uint32_t index = pin >> 3;

    /* Set electrical characteristics and AF before connecting the pin. */
    gpio->OTYPER &= ~(1U << pin);
    gpio->OSPEEDR = (gpio->OSPEEDR & ~mask) | (speed << shift);
    gpio->PUPDR &= ~mask;
    gpio->AFR[index] = (gpio->AFR[index] & ~af_mask) | (af << af_shift);
    gpio->MODER = (gpio->MODER & ~mask) | (2U << shift);
    return (gpio->MODER & mask) == (2U << shift) &&
           (gpio->OTYPER & (1U << pin)) == 0U &&
           (gpio->OSPEEDR & mask) == (speed << shift) &&
           (gpio->PUPDR & mask) == 0U &&
           (gpio->AFR[index] & af_mask) == (af << af_shift);
}
