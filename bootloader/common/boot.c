#include <boot.h>
#include <image.h>
#include <memory_map.h>
#include <stdint.h>


static inline uint32_t read_ipsr(void)
{
    uint32_t value;
    __asm__ volatile ("mrs %0, ipsr" : "=r"(value));
    return value;
}


static inline uint32_t read_control(void)
{
    uint32_t value;
    __asm__ volatile ("mrs %0, control" : "=r"(value));
    return value;
}


int boot_check_baremetal(const struct image_info *info)
{
    if (info == NULL)
        return BOOT_ERR_ARGUMENT;

    if (info->type != IMAGE_TYPE_BAREMETAL)
        return BOOT_ERR_TYPE;

    if (info->load_addr != MB_SDRAM_BASE)
        return BOOT_ERR_LOAD_ADDR;

    if (info->payload_size < MB_BAREMETAL_VECTOR_SIZE + 2U ||
        info->payload_size > MB_BAREMETAL_MAX_IMAGE_SIZE)
        return BOOT_ERR_SIZE;

    /* The fixed SDRAM stack top is already checked for alignment. */
    if (info->initial_msp != MB_SDRAM_END)
        return BOOT_ERR_MSP;

    /* Preserve the Thumb bit in the entry pointer; strip it only
     * for the instruction address bounds check. */
    if ((info->entry_addr & UINT32_C(1)) == 0U)
        return BOOT_ERR_ENTRY;

    const uint32_t reset_addr = info->entry_addr & ~UINT32_C(1);
    if (reset_addr < info->load_addr)
        return BOOT_ERR_ENTRY;

    const uint32_t entry_offset = reset_addr - info->load_addr;
    if (entry_offset < MB_BAREMETAL_VECTOR_SIZE ||
        entry_offset >= info->payload_size)
        return BOOT_ERR_ENTRY;

    if (info->payload_size - entry_offset < 2U)
        return BOOT_ERR_ENTRY;

    /* Require privileged Thread mode, MSP, no active FP context. */
    if (read_ipsr() != 0U)
        return BOOT_ERR_CONTEXT;

    if (read_control() != 0U)
        return BOOT_ERR_CONTROL;

    /* Read the actual destination vectors, not the Flash source. */
    const volatile uint32_t *vectors =
        (const volatile uint32_t *)(uintptr_t)info->load_addr;

    if (vectors[0] != info->initial_msp ||
        vectors[1] != info->entry_addr)
        return BOOT_ERR_VECTOR;

    return BOOT_OK;
}
