#ifndef MINIBOOT_STM32F429_FLASH_H
#define MINIBOOT_STM32F429_FLASH_H

#include <stdint.h>
#include <stddef.h>

#define FLASH_BASE UINT32_C(0x40023C00)

struct flash_regs {
    volatile uint32_t ACR;
};

/* Flash register pointer */
#define FLASH ((struct flash_regs *)(uintptr_t)FLASH_BASE)

/* Latency mask & values */
#define FLASH_ACR_LATENCY_MASK (0xFU << 0)
#define FLASH_ACR_LATENCY_0WS  (0U << 0)
#define FLASH_ACR_LATENCY_1WS  (1U << 0)
#define FLASH_ACR_LATENCY_2WS  (2U << 0)
#define FLASH_ACR_LATENCY_3WS  (3U << 0)
#define FLASH_ACR_LATENCY_4WS  (4U << 0)
#define FLASH_ACR_LATENCY_5WS  (5U << 0)
#define FLASH_ACR_LATENCY_6WS  (6U << 0)
#define FLASH_ACR_LATENCY_7WS  (7U << 0)
#define FLASH_ACR_LATENCY_8WS  (8U << 0)
#define FLASH_ACR_LATENCY_9WS  (9U << 0)
#define FLASH_ACR_LATENCY_10WS (10U << 0)
#define FLASH_ACR_LATENCY_11WS (11U << 0)
#define FLASH_ACR_LATENCY_12WS (12U << 0)
#define FLASH_ACR_LATENCY_13WS (13U << 0)
#define FLASH_ACR_LATENCY_14WS (14U << 0)
#define FLASH_ACR_LATENCY_15WS (15U << 0)

/* Acceleration enable masks */
#define FLASH_ACR_PRFTEN (UINT32_C(1) << 8)
#define FLASH_ACR_ICEN   (UINT32_C(1) << 9)
#define FLASH_ACR_DCEN   (UINT32_C(1) << 10)

/* Cach reset masks */
#define FLASH_ACR_ICRST (UINT32_C(1) << 11)
#define FLASH_ACR_DCRST (UINT32_C(1) << 12)

/* Register offset and size assertions. */
_Static_assert(offsetof(struct flash_regs, ACR) == 0x00, "FLASH ACR offset");
_Static_assert(sizeof(struct flash_regs) == 0x04, "FLASH prefix size");

#endif
