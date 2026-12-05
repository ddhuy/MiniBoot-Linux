#ifndef MINIBOOT_MEMORY_MAP_H
#define MINIBOOT_MEMORY_MAP_H
#include <stdint.h>

/* Keep synchronized with both linker scripts. Upper bounds are exclusive. */
#define MB_SDRAM_BASE         UINT32_C(0xD0000000)
#define MB_SDRAM_SIZE         UINT32_C(0x00800000)
#define MB_SDRAM_END          (MB_SDRAM_BASE + MB_SDRAM_SIZE)

_Static_assert((MB_SDRAM_BASE & (MB_SDRAM_SIZE - 1U)) == 0U,
               "SDRAM MPU region alignment");
_Static_assert((MB_SDRAM_SIZE & (MB_SDRAM_SIZE - 1U)) == 0U,
               "SDRAM size must be a power of two");
#endif
