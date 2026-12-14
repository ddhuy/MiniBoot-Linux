#include <assert.h>
#include <stddef.h>
#include <stdint.h>
#include <stdio.h>
#include <string.h>

#include <crc32.h>
#include <image.h>
#include <loader.h>
#include <loader_internal.h>
#include <memory_map.h>

#include "image_fixture.h"

static unsigned tests_passed;

static void pass(const char *name)
{
    ++tests_passed;
    printf("PASS: %s\n", name);
}

/* Synthetic metadata for the internal loading algorithm only. */
static struct image_info make_info(const uint8_t *source, size_t size)
{
    return (struct image_info) {
        .type = IMAGE_TYPE_BAREMETAL,
        .payload = source,
        .payload_size = size,
        .load_addr = MB_SDRAM_BASE,
        .payload_crc32 = crc32_compute(source, size),
    };
}

static void test_success(const char *name, size_t size,
                         size_t source_offset, size_t destination_offset,
                         size_t extra_capacity)
{
    _Alignas(uint32_t) uint8_t source[608];
    _Alignas(uint32_t) uint8_t destination[608];
    uint8_t saved_source[sizeof(source)];
    for (size_t i = 0; i < sizeof(source); ++i)
        source[i] = (uint8_t)(i * 13U + 3U);
    memcpy(saved_source, source, sizeof(source));
    memset(destination, 0xCC, sizeof(destination));

    struct image_info info = make_info(source + source_offset, size);
    unsigned char saved_info[sizeof(info)];
    memcpy(saved_info, &info, sizeof(info));
    assert(destination_offset + size + extra_capacity <= sizeof(destination));
    assert(image_load_into(destination + destination_offset,
                           size + extra_capacity, &info) == LOADER_OK);
    assert(memcmp(destination + destination_offset, info.payload, size) == 0);
    assert(memcmp(source, saved_source, sizeof(source)) == 0);
    assert(memcmp(&info, saved_info, sizeof(info)) == 0);
    for (size_t i = 0; i < destination_offset; ++i)
        assert(destination[i] == 0xCCU);
    for (size_t i = destination_offset + size; i < sizeof(destination); ++i)
        assert(destination[i] == 0xCCU);
    pass(name);
}

static void test_pre_copy_errors(void)
{
    const uint8_t source[] = { 0x11U, 0x22U, 0x33U, 0x44U, 0x55U };
    uint8_t destination[sizeof(source) + 2U];
    uint8_t saved[sizeof(destination)];
    memset(destination, 0xA5, sizeof(destination));
    memcpy(saved, destination, sizeof(saved));
    struct image_info info = make_info(source, sizeof(source));

    assert(image_load_into(destination, sizeof(destination), NULL) ==
           LOADER_ERR_ARGUMENT);
    assert(memcmp(destination, saved, sizeof(saved)) == 0);
    pass("NULL info");
    assert(image_load_into(NULL, sizeof(destination), &info) ==
           LOADER_ERR_ARGUMENT);
    pass("NULL destination");
    info.payload = NULL;
    assert(image_load_into(destination, sizeof(destination), &info) ==
           LOADER_ERR_ARGUMENT);
    assert(memcmp(destination, saved, sizeof(saved)) == 0);
    pass("NULL source");
    info = make_info(source, sizeof(source));
    info.payload_size = 0U;
    assert(image_load_into(destination, sizeof(destination), &info) ==
           LOADER_ERR_SIZE);
    assert(memcmp(destination, saved, sizeof(saved)) == 0);
    pass("zero payload length");
    info = make_info(source, sizeof(source));
    assert(image_load_into(destination, 0U, &info) == LOADER_ERR_SIZE);
    assert(memcmp(destination, saved, sizeof(saved)) == 0);
    pass("zero destination capacity");
    assert(image_load_into(destination + 1U, sizeof(source) - 1U, &info) ==
           LOADER_ERR_SIZE);
    assert(memcmp(destination, saved, sizeof(saved)) == 0);
    pass("destination one byte too small");
}

static void test_overlap(void)
{
    const struct {
        size_t src;
        size_t dst;
        int expected;
        const char *name;
    } cases[] = {
        { 1U, 1U, LOADER_ERR_OVERLAP, "identical ranges" },
        { 1U, 2U, LOADER_ERR_OVERLAP, "forward partial overlap" },
        { 2U, 1U, LOADER_ERR_OVERLAP, "reverse partial overlap" },
        { 1U, 16U, LOADER_ERR_OVERLAP, "forward one-byte overlap" },
        { 16U, 1U, LOADER_ERR_OVERLAP, "reverse one-byte overlap" },
        { 1U, 17U, LOADER_OK, "forward adjacent ranges" },
        { 17U, 1U, LOADER_OK, "reverse adjacent ranges" },
        { 1U, 18U, LOADER_OK, "forward one-byte gap" },
        { 18U, 1U, LOADER_OK, "reverse one-byte gap" },
    };
    for (size_t i = 0; i < sizeof(cases) / sizeof(cases[0]); ++i)
    {
        uint8_t memory[36], saved[sizeof(memory)], expected[sizeof(memory)];
        const size_t size = 16U;
        for (size_t j = 0; j < sizeof(memory); ++j)
            memory[j] = (uint8_t)(j + 1U);
        memcpy(saved, memory, sizeof(memory));
        memcpy(expected, memory, sizeof(memory));
        const struct image_info info = make_info(memory + cases[i].src, size);
        if (cases[i].expected == LOADER_OK)
            memcpy(expected + cases[i].dst, saved + cases[i].src, size);
        assert(image_load_into(memory + cases[i].dst, size, &info) ==
               cases[i].expected);
        assert(memcmp(memory, expected, sizeof(memory)) == 0);
        pass(cases[i].name);
    }
}

static void test_crc_failure(void)
{
    const uint8_t source[] = { 1U, 2U, 3U, 4U, 5U };
    uint8_t destination[sizeof(source) + 2U];
    memset(destination, 0xA5, sizeof(destination));
    struct image_info info = make_info(source, sizeof(source));
    info.payload_crc32 ^= UINT32_C(1);
    assert(image_load_into(destination + 1U, sizeof(source), &info) ==
           LOADER_ERR_DEST_CRC);
    /* The bytes were copied even though the expected CRC was wrong. */
    assert(memcmp(destination + 1U, source, sizeof(source)) == 0);
    assert(destination[0] == 0xA5U);
    assert(destination[sizeof(destination) - 1U] == 0xA5U);
    pass("CRC mismatch after copy, guard bytes preserved");
}

static void test_wrapper_rejections(void)
{
    const uint8_t source[] = { 1U, 2U, 3U, 4U, 5U };
    struct image_info info = make_info(source, sizeof(source));
    /* Only exercise paths that reject before accessing physical SDRAM. */
    assert(image_load(NULL) == LOADER_ERR_ARGUMENT);
    pass("public wrapper NULL info");
    info.payload = NULL;
    assert(image_load(&info) == LOADER_ERR_ARGUMENT);
    pass("public wrapper NULL payload");
    info = make_info(source, sizeof(source));
    info.load_addr = MB_SDRAM_BASE + 4U;
    assert(image_load(&info) == LOADER_ERR_DEST_ADDR);
    pass("public wrapper invalid address");
    info.load_addr = MB_SDRAM_BASE;
    info.payload_size = 0U;
    assert(image_load(&info) == LOADER_ERR_SIZE);
    pass("public wrapper empty payload");
    /* Deliberately invalid metadata: rejection must occur before any read. */
    info.payload_size = (size_t)MB_BAREMETAL_MAX_IMAGE_SIZE + 1U;
    assert(image_load(&info) == LOADER_ERR_SIZE);
    pass("public wrapper oversized payload");
}

static void test_validate_then_load(void)
{
    struct image_fixture fixture;
    fixture_init(&fixture);
    struct image_info info;
    uint8_t destination[TEST_PAYLOAD_SIZE];
    assert(image_validate(&fixture, sizeof(fixture), &info) == IMAGE_OK);
    assert(image_load_into(destination, sizeof(destination), &info) == LOADER_OK);
    assert(memcmp(destination, fixture.payload, sizeof(destination)) == 0);
    assert(crc32_compute(destination, sizeof(destination)) == fixture.header.crc32);
    pass("integration: validated image to host destination (header excluded)");
}

int main(void)
{
    test_success("five bytes, exact capacity", 5U, 0U, 1U, 0U);
    test_success("596 bytes, aligned source/destination", 596U, 0U, 4U, 0U);
    test_success("599 bytes, unaligned source", 599U, 1U, 4U, 0U);
    test_success("596 bytes, unaligned destination, extra capacity",
                 596U, 0U, 3U, 4U);
    test_success("one byte", 1U, 3U, 2U, 0U);
    test_pre_copy_errors();
    test_overlap();
    test_crc_failure();
    test_wrapper_rejections();
    test_validate_then_load();
    printf("Image loader: %u cases passed\n", tests_passed);
    return 0;
}
