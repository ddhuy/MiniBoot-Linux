#include <assert.h>
#include <stddef.h>
#include <stdint.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>

#include "image_fixture.h"

static unsigned tests_passed;
static const uint8_t sentinel_byte = 0x5AU;

static void pass(const char *name)
{
    ++tests_passed;
    printf("PASS: %s\n", name);
}

static struct image_info sentinel_info(void)
{
    return (struct image_info) {
        .type = 99U,
        .payload = &sentinel_byte,
        .payload_size = 1U,
        .load_addr = 0x20000000U,
        .entry_addr = 0x20000001U,
        .initial_msp = 0x20001000U,
        .payload_crc32 = 0x12345678U,
    };
}

/* Check the precise error, output preservation and source preservation. */
static void expect_failure(const char *name, const void *source,
                           size_t capacity, int expected)
{
    struct image_info info = sentinel_info();
    unsigned char saved_info[sizeof(info)];
    memcpy(saved_info, &info, sizeof(info));

    unsigned char *saved_source = NULL;
    if (source != NULL && capacity != 0U)
    {
        saved_source = malloc(capacity);
        assert(saved_source != NULL);
        memcpy(saved_source, source, capacity);
    }

    int status = image_validate(source, capacity, &info);
    if (status != expected)
        fprintf(stderr, "%s: expected %d, got %d\n", name, expected, status);
    assert(status == expected);
    assert(memcmp(saved_info, &info, sizeof(info)) == 0);
    if (saved_source != NULL)
        assert(memcmp(saved_source, source, capacity) == 0);
    free(saved_source);
    pass(name);
}

static void expect_success(const char *name, const void *source,
                           size_t capacity,
                           const struct image_header *expected)
{
    struct image_info info = sentinel_info();
    unsigned char *saved_source = malloc(capacity);
    assert(saved_source != NULL);
    memcpy(saved_source, source, capacity);

    assert(image_validate(source, capacity, &info) == IMAGE_OK);
    assert(info.type == expected->type);
    assert(info.payload == (const uint8_t *)source + sizeof(*expected));
    assert(info.payload_size == expected->image_size);
    assert(info.load_addr == expected->load_addr);
    assert(info.entry_addr == expected->entry_addr);
    assert(info.initial_msp == MB_SDRAM_END);
    assert(info.payload_crc32 == expected->crc32);
    assert(memcmp(saved_source, source, capacity) == 0);
    free(saved_source);
    pass(name);
}

static void test_arguments_and_header(void)
{
    struct image_fixture fixture;
    fixture_init(&fixture);
    expect_success("complete valid image", &fixture, sizeof(fixture),
                   &fixture.header);
    expect_failure("NULL source", NULL, 0U, IMAGE_ERR_ARGUMENT);
    assert(image_validate(&fixture, sizeof(fixture), NULL) == IMAGE_ERR_ARGUMENT);
    pass("NULL output");

    expect_failure("zero capacity", &fixture, 0U, IMAGE_ERR_HEADER_SIZE);
    uint8_t truncated[sizeof(struct image_header) - 1U];
    memcpy(truncated, &fixture.header, sizeof(truncated));
    expect_failure("truncated header (exact allocation)", truncated,
                   sizeof(truncated), IMAGE_ERR_HEADER_SIZE);
    expect_failure("header only", &fixture.header, sizeof(fixture.header),
                   IMAGE_ERR_SOURCE_BOUNDS);

    fixture.header.magic ^= UINT32_C(1);
    expect_failure("invalid magic", &fixture, sizeof(fixture), IMAGE_ERR_MAGIC);
    fixture_init(&fixture);
    fixture.header.version++;
    expect_failure("unsupported version", &fixture, sizeof(fixture),
                   IMAGE_ERR_VERSION);
    fixture_init(&fixture);
    fixture.header.header_crc32 ^= UINT32_C(1);
    expect_failure("header CRC mismatch", &fixture, sizeof(fixture),
                   IMAGE_ERR_HEADER_CRC);
    fixture_init(&fixture);
    fixture.header.type = IMAGE_TYPE_LINUX;
    fixture_header_crc(&fixture.header);
    expect_failure("unsupported type with correct header CRC", &fixture,
                   sizeof(fixture), IMAGE_ERR_TYPE);

    fixture_init(&fixture);
    _Alignas(struct image_header) uint8_t unaligned[sizeof(fixture) + 1U];
    memcpy(unaligned + 1U, &fixture, sizeof(fixture));
    expect_success("unaligned complete source", unaligned + 1U,
                   sizeof(fixture), &fixture.header);

    uint8_t padded[sizeof(fixture) + 1U];
    memcpy(padded, &fixture, sizeof(fixture));
    padded[sizeof(fixture)] = 0xCCU;
    expect_success("extra source capacity", padded, sizeof(padded),
                   &fixture.header);
}

static void test_source_and_destination_bounds(void)
{
    struct image_fixture fixture;
    fixture_init(&fixture);
    uint8_t truncated[sizeof(fixture) - 1U];
    memcpy(truncated, &fixture, sizeof(truncated));
    expect_failure("payload one byte short (exact allocation)", truncated,
                   sizeof(truncated), IMAGE_ERR_SOURCE_BOUNDS);
    fixture.header.image_size = 0U;
    fixture_header_crc(&fixture.header);
    expect_failure("empty payload", &fixture, sizeof(fixture),
                   IMAGE_ERR_PAYLOAD_SIZE);
    fixture_init(&fixture);
    fixture.header.image_size = UINT32_MAX;
    fixture_header_crc(&fixture.header);
    expect_failure("huge declared size without addition wrap", &fixture,
                   sizeof(fixture), IMAGE_ERR_SOURCE_BOUNDS);
    fixture.header.image_size = MB_BAREMETAL_MAX_IMAGE_SIZE + 1U;
    fixture_header_crc(&fixture.header);
    expect_failure("source bounds precede destination bounds", &fixture,
                   sizeof(fixture), IMAGE_ERR_SOURCE_BOUNDS);
    fixture_init(&fixture);
    fixture.header.load_addr = MB_SDRAM_BASE + 4U;
    fixture_header_crc(&fixture.header);
    expect_failure("wrong fixed load address", &fixture, sizeof(fixture),
                   IMAGE_ERR_LOAD_ADDR);

    /* Give the parser real readable storage for every supplied capacity. */
    const size_t max = MB_BAREMETAL_MAX_IMAGE_SIZE;
    const size_t allocation = sizeof(struct image_header) + max + 1U;
    uint8_t *buffer = malloc(allocation);
    assert(buffer != NULL);
    struct image_header *header = (struct image_header *)buffer;
    uint8_t *payload = buffer + sizeof(*header);
    fixture_init_parts(header, payload, max);
    expect_success("exact maximum destination size", buffer,
                   sizeof(*header) + max, header);
    header->image_size = (uint32_t)(max - 1U);
    fixture_refresh(header, payload, max);
    expect_success("one below maximum destination size", buffer,
                   sizeof(*header) + max - 1U, header);
    header->image_size = (uint32_t)(max + 1U);
    payload[max] = 0U;
    fixture_header_crc(header);
    expect_failure("one beyond destination capacity", buffer, allocation,
                   IMAGE_ERR_DEST_BOUNDS);
    free(buffer);

    const size_t flash_capacity = MB_IMAGE_STORAGE_SIZE;
    buffer = malloc(flash_capacity);
    assert(buffer != NULL);
    header = (struct image_header *)buffer;
    payload = buffer + sizeof(*header);
    fixture_init_parts(header, payload, flash_capacity - sizeof(*header));
    expect_success("exact Flash storage capacity", buffer, flash_capacity,
                   header);
    header->image_size++;
    fixture_header_crc(header);
    expect_failure("one beyond Flash storage capacity", buffer,
                   flash_capacity, IMAGE_ERR_SOURCE_BOUNDS);
    free(buffer);
}

static void test_payload_and_vectors(void)
{
    struct image_fixture fixture;
    fixture_init(&fixture);
    fixture.payload[100] ^= 1U;
    expect_failure("payload CRC mismatch", &fixture, sizeof(fixture),
                   IMAGE_ERR_PAYLOAD_CRC);
    fixture_init(&fixture);
    fixture_write_le32(fixture.payload, MB_SDRAM_END - 8U);
    fixture_refresh(&fixture.header, fixture.payload, sizeof(fixture.payload));
    expect_failure("wrong initial MSP, valid CRCs", &fixture, sizeof(fixture),
                   IMAGE_ERR_MSP);
    fixture_init(&fixture);
    fixture_set_entry(&fixture, TEST_ENTRY_ADDR & ~UINT32_C(1));
    expect_failure("missing Thumb bit, valid CRCs", &fixture, sizeof(fixture),
                   IMAGE_ERR_THUMB);
    fixture_init(&fixture);
    fixture.header.entry_addr += 2U;
    fixture_header_crc(&fixture.header);
    expect_failure("header/reset-vector disagreement", &fixture,
                   sizeof(fixture), IMAGE_ERR_ENTRY_MISMATCH);

    /* Exact short allocation: vector words must not be read prematurely. */
    struct image_header header = fixture.header;
    uint8_t tiny[sizeof(header) + 4U];
    header.image_size = 4U;
    memcpy(tiny + sizeof(header), fixture.payload, 4U);
    fixture_refresh(&header, tiny + sizeof(header), 4U);
    memcpy(tiny, &header, sizeof(header));
    expect_failure("four-byte payload (exact allocation)", tiny,
                   sizeof(tiny), IMAGE_ERR_VECTOR_SIZE);

    const struct {
        size_t size;
        int expected;
        const char *name;
    } length_cases[] = {
        { MB_BAREMETAL_VECTOR_SIZE - 1U, IMAGE_ERR_VECTOR_SIZE,
          "one byte short of vector table" },
        { MB_BAREMETAL_VECTOR_SIZE, IMAGE_ERR_ENTRY_RANGE,
          "vectors only, no entry bytes" },
        { MB_BAREMETAL_VECTOR_SIZE + 1U, IMAGE_ERR_ENTRY_RANGE,
          "only one entry byte" },
        { MB_BAREMETAL_VECTOR_SIZE + 2U, IMAGE_OK,
          "minimum accepted vector and entry length" },
    };
    for (size_t i = 0; i < sizeof(length_cases) / sizeof(length_cases[0]); ++i)
    {
        fixture_init(&fixture);
        fixture.header.image_size = (uint32_t)length_cases[i].size;
        fixture_refresh(&fixture.header, fixture.payload, sizeof(fixture.payload));
        const size_t capacity = sizeof(fixture.header) + length_cases[i].size;
        if (length_cases[i].expected == IMAGE_OK)
            expect_success(length_cases[i].name, &fixture, capacity,
                           &fixture.header);
        else
            expect_failure(length_cases[i].name, &fixture, capacity,
                           length_cases[i].expected);
    }
}

static void test_entry_boundaries(void)
{
    const struct {
        uint32_t entry;
        uint32_t size;
        int expected;
        const char *name;
    } cases[] = {
        { MB_SDRAM_BASE - 3U, TEST_PAYLOAD_SIZE, IMAGE_ERR_ENTRY_RANGE,
          "entry below load address" },
        { TEST_ENTRY_ADDR - 2U, TEST_PAYLOAD_SIZE, IMAGE_ERR_ENTRY_RANGE,
          "entry inside vector table" },
        { TEST_ENTRY_ADDR, TEST_PAYLOAD_SIZE, IMAGE_OK,
          "first permissible entry halfword" },
        { MB_SDRAM_BASE + TEST_PAYLOAD_SIZE - 1U, TEST_PAYLOAD_SIZE, IMAGE_OK,
          "last permissible entry halfword" },
        { MB_SDRAM_BASE + TEST_PAYLOAD_SIZE + 1U, TEST_PAYLOAD_SIZE,
          IMAGE_ERR_ENTRY_RANGE, "entry at exclusive payload end" },
        { MB_SDRAM_BASE + TEST_PAYLOAD_SIZE - 1U, TEST_PAYLOAD_SIZE - 1U,
          IMAGE_ERR_ENTRY_RANGE, "entry with one byte remaining" },
    };
    for (size_t i = 0; i < sizeof(cases) / sizeof(cases[0]); ++i)
    {
        struct image_fixture fixture;
        fixture_init(&fixture);
        fixture.header.image_size = cases[i].size;
        fixture_set_entry(&fixture, cases[i].entry);
        if (cases[i].expected == IMAGE_OK)
            expect_success(cases[i].name, &fixture, sizeof(fixture),
                           &fixture.header);
        else
            expect_failure(cases[i].name, &fixture, sizeof(fixture),
                           cases[i].expected);
    }
}

static void test_publish_on_success(void)
{
    struct image_fixture a, b;
    fixture_init(&a);
    fixture_init(&b);
    b.payload[500] ^= 1U;
    struct image_info info;
    assert(image_validate(&a, sizeof(a), &info) == IMAGE_OK);
    unsigned char saved[sizeof(info)];
    memcpy(saved, &info, sizeof(info));
    assert(image_validate(&b, sizeof(b), &info) == IMAGE_ERR_PAYLOAD_CRC);
    assert(memcmp(saved, &info, sizeof(info)) == 0);
    assert(info.payload == a.payload);
    pass("failed validation preserves previous successful metadata");

    fixture_refresh(&b.header, b.payload, sizeof(b.payload));
    assert(image_validate(&b, sizeof(b), &info) == IMAGE_OK);
    assert(info.payload == b.payload);
    assert(info.payload_crc32 == b.header.crc32);
    assert(info.payload_crc32 != a.header.crc32);
    pass("subsequent successful validation publishes new metadata");
}

int main(void)
{
    test_arguments_and_header();
    test_source_and_destination_bounds();
    test_payload_and_vectors();
    test_entry_boundaries();
    test_publish_on_success();
    printf("Image validator: %u cases passed\n", tests_passed);
    return 0;
}
