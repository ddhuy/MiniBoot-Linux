#include <barrier.h>
#include <crc32.h>
#include <mem.h>
#include <memory_map.h>
#include <image.h>
#include <loader_internal.h>
#include <loader.h>


static int ranges_overlap(
    uintptr_t src,
    uintptr_t dst,
    size_t size
)
{
    if (src < dst)
        return (dst - src) < size;

    return (src - dst) < size;
}


/**
 * 
 */
int image_load_into(
    void * destination,
    size_t destination_capacity,
    const struct image_info *info
)
{
    if (info == NULL || destination == NULL || info->payload == NULL)
        return LOADER_ERR_ARGUMENT;

    if (info->payload_size == 0U || info->payload_size > destination_capacity)
        return LOADER_ERR_SIZE;

    const uintptr_t src_addr = (uintptr_t) info->payload;
    const uintptr_t dst_addr = (uintptr_t) destination;

    if (ranges_overlap(src_addr, dst_addr, info->payload_size))
        return LOADER_ERR_OVERLAP;

    mb_memcpy(destination, info->payload, info->payload_size);

    mb_dsb();

    uint32_t actual_crc = crc32_compute(destination, info->payload_size);
    if (actual_crc != info->payload_crc32)
        return LOADER_ERR_DEST_CRC;

    return LOADER_OK;
}


int image_load(const struct image_info *info)
{
    /* Check info and payload pointers. */
    if (info == NULL || info->payload == NULL)
        return LOADER_ERR_ARGUMENT;

    /* Check load_addr against MB_SDRAM_BASE. */
    if (info->load_addr != MB_SDRAM_BASE)
        return LOADER_ERR_DEST_ADDR;

    /* Check payload_size against
       MB_BAREMETAL_MAX_IMAGE_SIZE. */
    if (info->payload_size == 0U ||
        info->payload_size > MB_BAREMETAL_MAX_IMAGE_SIZE)
        return LOADER_ERR_SIZE;

    void *destination = (void *)(uintptr_t)info->load_addr;

    return image_load_into(
        destination,
        MB_BAREMETAL_MAX_IMAGE_SIZE,
        info
    );
}