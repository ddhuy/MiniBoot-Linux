#ifndef MINIBOOT_MEMORY_MAP_H
#define MINIBOOT_MEMORY_MAP_H

#include <stddef.h>
#include <stdint.h>


/* Keep synchronized with both linker scripts. Upper bounds are exclusive. */
#define MB_SDRAM_BASE         UINT32_C(0xD0000000)
#define MB_SDRAM_SIZE         UINT32_C(0x00800000)
#define MB_SDRAM_END          (MB_SDRAM_BASE + MB_SDRAM_SIZE)

_Static_assert(MB_SDRAM_SIZE != 0U, "SDRAM size must be nonzero");
_Static_assert(MB_SDRAM_SIZE <= UINT32_MAX - MB_SDRAM_BASE,
               "SDRAM end overflows");
_Static_assert((MB_SDRAM_BASE & (MB_SDRAM_SIZE - 1U)) == 0U,
               "SDRAM MPU region alignment");
_Static_assert((MB_SDRAM_SIZE & (MB_SDRAM_SIZE - 1U)) == 0U,
              "SDRAM size must be a power of two");
_Static_assert((MB_SDRAM_END & 0x7U) == 0U,
              "Initial MSP must be 8-byte aligned");

/* Persistent image storage in internal Flash. */
#define MB_IMAGE_STORAGE_BASE          UINT32_C(0x08020000)
#define MB_IMAGE_STORAGE_SIZE          UINT32_C(0x001E0000)
#define MB_IMAGE_STORAGE_END           (MB_IMAGE_STORAGE_BASE + MB_IMAGE_STORAGE_SIZE)

_Static_assert(MB_IMAGE_STORAGE_SIZE <= UINT32_MAX - MB_IMAGE_STORAGE_BASE,
               "Flash image storage end overflows");

/* Stage 2 bare-metal stack reservation. */
#define MB_BAREMETAL_STACK_SIZE        UINT32_C(0x00001000)
#define MB_BAREMETAL_STACK_LIMIT       (MB_SDRAM_END - MB_BAREMETAL_STACK_SIZE)
#define MB_BAREMETAL_MAX_IMAGE_SIZE    (MB_BAREMETAL_STACK_LIMIT - MB_SDRAM_BASE)

_Static_assert(MB_BAREMETAL_STACK_SIZE != 0U,
               "The bare-metal stack size is 0");
_Static_assert(MB_BAREMETAL_STACK_SIZE < MB_SDRAM_SIZE,
               "Bare-metal stack must leave space for the payload");

/* Stage 2 bare-metal vector table (keep synchronized with startup.S). */
#define MB_BAREMETAL_VECTOR_COUNT      107U

#define MB_BAREMETAL_VECTOR_SIZE       \
    (MB_BAREMETAL_VECTOR_COUNT * sizeof(uint32_t))

#define MB_BAREMETAL_VECTOR_ALIGNMENT  512U

_Static_assert(MB_BAREMETAL_VECTOR_COUNT >= 2U,
               "Vector table must contain MSP and reset vector");
_Static_assert(MB_BAREMETAL_VECTOR_ALIGNMENT != 0U,
               "Vector table alignment must be nonzero");
_Static_assert((MB_BAREMETAL_VECTOR_ALIGNMENT &
                (MB_BAREMETAL_VECTOR_ALIGNMENT - 1U)) == 0U,
               "Vector table alignment must be a power of two");
_Static_assert(MB_BAREMETAL_VECTOR_ALIGNMENT >= 128U,
               "Vector table alignment is below architectural minimum");
_Static_assert(MB_BAREMETAL_VECTOR_ALIGNMENT >= MB_BAREMETAL_VECTOR_SIZE,
               "Vector table alignment is insufficient");
_Static_assert((MB_SDRAM_BASE & (MB_BAREMETAL_VECTOR_ALIGNMENT - 1U)) == 0U,
               "Bare-metal vector table is not aligned");

#endif /* MINIBOOT_MEMORY_MAP_H */
