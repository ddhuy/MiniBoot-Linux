#include <assert.h>
#include <stdint.h>
#include <stdio.h>

#include <crc32.h>

int main(void)
{
    const char data[] = "123456789";

    uint32_t crc = crc32_compute(data, sizeof(data) - 1);

    printf("CRC32 = 0x%08X\n", (unsigned int)crc);

    assert(crc == 0xCBF43926U);

    assert(crc32_compute(NULL, 0) == 0U);

    puts("CRC32 tests passed");

    return 0;
}