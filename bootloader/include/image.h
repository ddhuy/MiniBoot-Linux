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

#endif /* MINIBOOT_IMAGE_H */
