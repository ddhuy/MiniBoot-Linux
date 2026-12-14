#ifndef MINIBOOT_TEST_IMAGE_FIXTURE_H
#define MINIBOOT_TEST_IMAGE_FIXTURE_H

#include <assert.h>
#include <stddef.h>
#include <stdint.h>
#include <string.h>

#include <crc32.h>
#include <image.h>
#include <memory_map.h>

#define TEST_PAYLOAD_SIZE 596U
#define TEST_ENTRY_ADDR \
    (MB_SDRAM_BASE + (uint32_t)MB_BAREMETAL_VECTOR_SIZE + UINT32_C(1))

struct image_fixture
{
    struct image_header header;
    uint8_t payload[TEST_PAYLOAD_SIZE];
};

_Static_assert(offsetof(struct image_fixture, payload) ==
               sizeof(struct image_header), "Fixture payload offset");
_Static_assert(sizeof(struct image_fixture) ==
               sizeof(struct image_header) + TEST_PAYLOAD_SIZE,
               "Unexpected fixture padding");

/* The production V1 parser and native header fixture require LE hosts. */
static inline void fixture_require_little_endian(void)
{
    const uint32_t word = UINT32_C(1);
    assert(*(const unsigned char *)&word == 1U);
}

static inline void fixture_write_le32(uint8_t *dst, uint32_t value)
{
    for (unsigned i = 0; i < 4U; ++i)
        dst[i] = (uint8_t)(value >> (8U * i));
}

static inline void fixture_header_crc(struct image_header *header)
{
    header->header_crc32 = crc32_compute(
        header, offsetof(struct image_header, header_crc32));
}

static inline void fixture_refresh(struct image_header *header,
                                   const uint8_t *payload,
                                   size_t payload_capacity)
{
    assert(header->image_size <= payload_capacity);
    header->crc32 = crc32_compute(payload, header->image_size);
    fixture_header_crc(header);
}

/* Synthetic payload for structural tests, not a runnable application. */
static inline void fixture_init_parts(struct image_header *header,
                                      uint8_t *payload, size_t size)
{
    fixture_require_little_endian();
    assert(size >= MB_BAREMETAL_VECTOR_SIZE + 2U);
    assert(size <= UINT32_MAX);

    memset(payload, 0xA5, size);
    memset(payload, 0, MB_BAREMETAL_VECTOR_SIZE);
    fixture_write_le32(payload, MB_SDRAM_END);
    fixture_write_le32(payload + 4U, TEST_ENTRY_ADDR);
    payload[MB_BAREMETAL_VECTOR_SIZE] = 0x70U;
    payload[MB_BAREMETAL_VECTOR_SIZE + 1U] = 0x47U;

    *header = (struct image_header) {
        .magic = IMAGE_MAGIC,
        .version = IMAGE_VERSION,
        .type = IMAGE_TYPE_BAREMETAL,
        .image_size = (uint32_t)size,
        .load_addr = MB_SDRAM_BASE,
        .entry_addr = TEST_ENTRY_ADDR,
    };
    fixture_refresh(header, payload, size);
}

static inline void fixture_init(struct image_fixture *fixture)
{
    fixture_init_parts(&fixture->header, fixture->payload,
                       sizeof(fixture->payload));
}

static inline void fixture_set_entry(struct image_fixture *fixture,
                                     uint32_t entry)
{
    fixture->header.entry_addr = entry;
    fixture_write_le32(fixture->payload + 4U, entry);
    fixture_refresh(&fixture->header, fixture->payload,
                    sizeof(fixture->payload));
}

#endif /* MINIBOOT_TEST_IMAGE_FIXTURE_H */
