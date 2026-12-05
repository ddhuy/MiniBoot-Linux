#ifndef MINIBOOT_GPIO_H
#define MINIBOOT_GPIO_H
#include <stdbool.h>
#include <stdint.h>
/* Caller enables the port clock first. Configure AF, push-pull, no pull. */
bool gpio_config_af(uint32_t port, uint32_t pin, uint32_t af, uint32_t speed);
#endif
