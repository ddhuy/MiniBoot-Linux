#ifndef MINIBOOT_STM32F429_GPIO_H
#define MINIBOOT_STM32F429_GPIO_H
#include <stdint.h>
#include <stddef.h>

#define GPIOA_BASE UINT32_C(0x40020000)
#define GPIO_PORT_BASE(port) (GPIOA_BASE + (uint32_t)(port) * 0x400U)
#define GPIO_PORT_A 0U
#define GPIO_PORT_B 1U
#define GPIO_PORT_C 2U
#define GPIO_PORT_D 3U
#define GPIO_PORT_E 4U
#define GPIO_PORT_F 5U
#define GPIO_PORT_G 6U
#define GPIO_AF_FMC 12U

struct gpio_regs {
    volatile uint32_t MODER, OTYPER, OSPEEDR, PUPDR;
    volatile uint32_t IDR, ODR, BSRR, LCKR;
    volatile uint32_t AFR[2];
};
#define GPIO(port) ((struct gpio_regs *)(uintptr_t)GPIO_PORT_BASE(port))
_Static_assert(offsetof(struct gpio_regs, MODER) == 0x00, "GPIO MODER");
_Static_assert(offsetof(struct gpio_regs, OSPEEDR) == 0x08, "GPIO OSPEEDR");
_Static_assert(offsetof(struct gpio_regs, AFR) == 0x20, "GPIO AFRL");
_Static_assert(sizeof(struct gpio_regs) == 0x28, "GPIO size");
#endif
