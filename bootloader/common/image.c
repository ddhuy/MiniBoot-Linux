#include <crc32.h>
#include <memory_map.h>
#include <image.h>

_Static_assert(MB_IMAGE_STORAGE_SIZE > sizeof(struct image_header),
               "Flash image storage cannot hold a nonempty image");


static void *byte_copy (
    void *dst,
    const void *src,
    size_t n
)
{
    unsigned char *d = dst;
    const unsigned char *s = src;

    for (size_t i = 0; i < n; ++i)
        d[i] = s[i];

    return dst;
}


/* Validate the fixed bare-metal destination region. */
static int image_validate_baremetal_destination (
    const struct image_header *header
)
{
    if (!header)
        return IMAGE_ERR_ARGUMENT;

    if (header->load_addr != MB_SDRAM_BASE)
        return IMAGE_ERR_LOAD_ADDR;

    if (header->image_size > MB_BAREMETAL_MAX_IMAGE_SIZE)
        return IMAGE_ERR_DEST_BOUNDS;

    return IMAGE_OK;
}


/* Validate the bare-metal boot contract after payload CRC verification. */
static int image_validate_baremetal_entry(
    const struct image_header *header,
    const uint8_t *payload,
    uint32_t *out_initial_msp
)
{
    if (header == NULL || payload == NULL || out_initial_msp == NULL)
        return IMAGE_ERR_ARGUMENT;

    if (header->image_size < MB_BAREMETAL_VECTOR_SIZE)
        return IMAGE_ERR_VECTOR_SIZE;

    uint32_t initial_msp;
    uint32_t reset_vector;

    byte_copy(&initial_msp, payload, sizeof(initial_msp));
    byte_copy(&reset_vector, payload + sizeof(initial_msp),
              sizeof(reset_vector));

    if (initial_msp != MB_SDRAM_END)
        return IMAGE_ERR_MSP;

    if ((reset_vector & UINT32_C(1)) == 0U)
        return IMAGE_ERR_THUMB;

    if (header->entry_addr != reset_vector)
        return IMAGE_ERR_ENTRY_MISMATCH;

    const uint32_t reset_addr = reset_vector & ~UINT32_C(1);

    if (reset_addr < header->load_addr)
        return IMAGE_ERR_ENTRY_RANGE;

    const uint32_t entry_offset =
        reset_addr - header->load_addr;

    if (entry_offset < MB_BAREMETAL_VECTOR_SIZE)
        return IMAGE_ERR_ENTRY_RANGE;

    if (entry_offset >= header->image_size)
        return IMAGE_ERR_ENTRY_RANGE;

    if (header->image_size - entry_offset < 2U)
        return IMAGE_ERR_ENTRY_RANGE;

    *out_initial_msp = initial_msp;

    return IMAGE_OK;
}


int image_validate (
    const void *image,
    size_t source_capacity,
    struct image_info *info
)
{
    struct image_header header;
    struct image_info validated_info = {0};
    uint32_t initial_msp;

    if (image == NULL || info == NULL)
        return IMAGE_ERR_ARGUMENT;

    if (source_capacity < sizeof(struct image_header))
        return IMAGE_ERR_HEADER_SIZE;

    /* Copy memory to the local Header */
    byte_copy(&header, image, sizeof(struct image_header));

    if (header.magic != IMAGE_MAGIC)
        return IMAGE_ERR_MAGIC;

    if (header.version != IMAGE_VERSION)
        return IMAGE_ERR_VERSION;

    const uint32_t actual_header_crc = crc32_compute(
        &header,
        offsetof(struct image_header, header_crc32)
    );
    if (header.header_crc32 != actual_header_crc)
        return IMAGE_ERR_HEADER_CRC;

    /* Only bare-metal images are supported at this stage. */
    if (header.type != IMAGE_TYPE_BAREMETAL)
        return IMAGE_ERR_TYPE;

    validated_info.type = header.type;
                
    if (header.image_size == 0U)
        return IMAGE_ERR_PAYLOAD_SIZE;

    /* The header availability check above makes subtraction safe. */
    const size_t payload_capacity = source_capacity - sizeof(header);
    if (header.image_size > payload_capacity)
        return IMAGE_ERR_SOURCE_BOUNDS;

    /* Reject invalid destinations before calculating the payload CRC. */
    int status = image_validate_baremetal_destination(&header);
    if (status != IMAGE_OK)
        return status;

    validated_info.load_addr = header.load_addr;
    validated_info.payload_size = header.image_size;

    /* Verify payload integrity before inspecting its vector table. */
    const uint8_t *payload = (const uint8_t *) image + sizeof(header);
    const uint32_t actual_payload_crc = crc32_compute(payload, header.image_size);
    if (header.crc32 != actual_payload_crc)
        return IMAGE_ERR_PAYLOAD_CRC;

    validated_info.payload = payload;
    validated_info.payload_crc32 = header.crc32;

    status = image_validate_baremetal_entry(&header, payload, &initial_msp);
    if (status != IMAGE_OK)
        return status;

    validated_info.initial_msp = initial_msp;
    validated_info.entry_addr = header.entry_addr;

    *info = validated_info;

    return IMAGE_OK;
}
