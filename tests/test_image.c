#include <assert.h>
#include <stddef.h>
#include <stdint.h>
#include <stdio.h>
#include <string.h>

#include <image.h>
#include <crc32.h>

static void update_header_crc(struct image_header *header)
{
    header->header_crc32 = crc32_compute(
        header,
        offsetof(struct image_header, header_crc32)
    );
}

static struct image_header make_valid_header(void)
{
    struct image_header header = {
        .magic      = IMAGE_MAGIC,
        .version    = IMAGE_VERSION,
        .type       = IMAGE_TYPE_BAREMETAL,
        .image_size = 596U,
        .load_addr  = 0xD0000000U,
        .entry_addr = 0xD00001ADU,
        .crc32      = 0x28397C51U,
    };

    update_header_crc(&header);

    return header;
}

static void test_valid_header(void)
{
    struct image_header header = make_valid_header();

    assert(image_validate(&header, sizeof(header))
           == IMAGE_OK);

    puts("PASS: Valid header");
}

static void test_truncated_header(void)
{
    struct image_header header = make_valid_header();

    assert(image_validate(&header, sizeof(header) - 1U)
           == IMAGE_ERR_HEADER_SIZE);

    puts("PASS: Truncated header");
}

static void test_unsupported_type(void)
{
    struct image_header header = make_valid_header();

    header.type = IMAGE_TYPE_LINUX;

    update_header_crc(&header);

    assert(image_validate(&header, sizeof(header))
           == IMAGE_ERR_TYPE);

    puts("PASS: Unsupported image type");
}

static void test_invalid_magic(void)
{
    struct image_header header = make_valid_header();

    header.magic = 0xBAADBEEF;

    update_header_crc(&header);

    assert(image_validate(&header, sizeof(header))
           == IMAGE_ERR_MAGIC);

    puts("PASS: Invalid magic");
}

static void test_unsupported_version(void)
{
    struct image_header header = make_valid_header();

    header.version = 0xB;

    update_header_crc(&header);

    assert(image_validate(&header, sizeof(header))
           == IMAGE_ERR_VERSION);

    puts("PASS: Unsupported version");
}

static void test_corrupted_header_crc32(void)
{
    struct image_header header = make_valid_header();

    header.header_crc32 = 0xBAADDAAB;

    assert(image_validate(&header, sizeof(header))
           == IMAGE_ERR_HEADER_CRC);

    puts("PASS: Corrupted Header CRC32");
}

static void test_unaligned_source_buffer(void)
{
    _Alignas(struct image_header)
    uint8_t buffer[sizeof(struct image_header) + 1];

    struct image_header header = make_valid_header();

    memcpy(&buffer[1], &header, sizeof(header));
    
    assert(image_validate(&buffer[1], sizeof(header))
           == IMAGE_OK);
           
    puts("PASS: Unsupported image type");
}

int main (void)
{
    test_valid_header();
    test_truncated_header();
    test_unsupported_type();
    test_invalid_magic();
    test_unsupported_version();
    test_corrupted_header_crc32();
    test_unaligned_source_buffer();

    puts("\nAll image header tests passed.");
    return 0;
}