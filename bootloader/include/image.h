#ifndef MINIBOOT_IMAGE_H
#define MINIBOOT_IMAGE_H

#include <stddef.h>
#include <stdint.h>

#define IMAGE_MAGIC      0x3149424DU /* MBI1 */
#define IMAGE_VERSION    0x01U

#define IMAGE_TYPE_BAREMETAL 0x01U
#define IMAGE_TYPE_UBOOT     0x02U
#define IMAGE_TYPE_LINUX     0x03U


/**
 * MiniBoot Image Format V1
 *
 * All fields are serialized in little-endian byte order.
 * The 32-byte header is followed immediately by the payload.
 *
 * image_size:
 *   Number of raw payload bytes, excluding the header,
 *   BSS and reserved stack.
 *
 * crc32:
 *   CRC-32/ISO-HDLC of exactly image_size payload bytes.
 *
 * header_crc32:
 *   CRC-32/ISO-HDLC of the first 28 bytes of the header,
 *   excluding the header_crc32 field itself.
 */
struct image_header
{
    uint32_t magic;
    uint32_t version;
    uint32_t type;
    uint32_t image_size;
    uint32_t load_addr;
    uint32_t entry_addr;
    uint32_t crc32;
    uint32_t header_crc32;
};

_Static_assert(sizeof(struct image_header) == 32, "Invalid image header size!");
_Static_assert(offsetof(struct image_header, magic) == 0, "Invalid magic offset!");
_Static_assert(offsetof(struct image_header, version) == 4, "Invalid version offset!");
_Static_assert(offsetof(struct image_header, type) == 8, "Invalid type offset!");
_Static_assert(offsetof(struct image_header, image_size) == 12, "Invalid image_size offset!");
_Static_assert(offsetof(struct image_header, load_addr) == 16, "Invalid load_addr offset!");
_Static_assert(offsetof(struct image_header, entry_addr) == 20, "Invalid entry_addr offset!");
_Static_assert(offsetof(struct image_header, crc32) == 24, "Invalid crc32 offset!");
_Static_assert(offsetof(struct image_header, header_crc32) == 28, "Invalid header_crc32 offset!");


/* Image validation results. */
enum image_error
{
    IMAGE_OK                 = 0,
    IMAGE_ERR_ARGUMENT       = -1,
    IMAGE_ERR_HEADER_SIZE    = -2,
    IMAGE_ERR_MAGIC          = -3,
    IMAGE_ERR_VERSION        = -4,
    IMAGE_ERR_HEADER_CRC     = -5,
    IMAGE_ERR_TYPE           = -6,
    IMAGE_ERR_PAYLOAD_SIZE   = -7,
    IMAGE_ERR_SOURCE_BOUNDS  = -8,
    IMAGE_ERR_LOAD_ADDR      = -9,
    IMAGE_ERR_DEST_BOUNDS    = -10,
    IMAGE_ERR_PAYLOAD_CRC    = -11,
    IMAGE_ERR_VECTOR_SIZE    = -12,
    IMAGE_ERR_MSP            = -13,
    IMAGE_ERR_THUMB          = -14,
    IMAGE_ERR_ENTRY_MISMATCH = -15,
    IMAGE_ERR_ENTRY_RANGE    = -16
};


/**
 * 
 */
struct image_info
{
    uint32_t type;

    const uint8_t *payload;
    size_t payload_size;

    uint32_t load_addr;
    uint32_t entry_addr;

    uint32_t initial_msp;

    uint32_t payload_crc32;
};


/**
 * Validate a MiniBoot V1 image and publish runtime information.
 *
 * The caller must provide a readable, stable source buffer
 * containing at least source_capacity accessible bytes.
 *
 * source_capacity includes the header and represents the
 * total permitted readable extent of the source.
 *
 * info must point to a writable, properly aligned image_info
 * object that does not overlap the source buffer.
 *
 * On success:
 *   Returns IMAGE_OK and publishes validated information.
 *
 * On failure:
 *   Returns a negative image error code and leaves info unchanged.
 *
 * The source buffer is not modified and must remain accessible
 * and unchanged until the loading operation is complete.
 *
 * This function does not load or execute the image.
 *
 * Independent runtime BSS validation, instruction decoding
 * and validation of every exception vector are not performed.
 *
 * The serialized image is little-endian. The current parser
 * requires a little-endian target or host.
 */
int image_validate (
    const void *image,
    size_t source_capacity,
    struct image_info *info
);

#endif /* MINIBOOT_IMAGE_H */
