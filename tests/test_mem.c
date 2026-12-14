#include <assert.h>
#include <stddef.h>
#include <stdint.h>
#include <stdio.h>
#include <string.h>

#include <mem.h>

int main(void)
{
    _Alignas(uint32_t) unsigned char source[608];
    _Alignas(uint32_t) unsigned char destination[608];
    unsigned char saved_source[sizeof(source)];
    unsigned cases = 0U;

    for (size_t i = 0; i < sizeof(source); ++i)
        source[i] = (unsigned char)(i * 37U + 11U);
    memcpy(saved_source, source, sizeof(source));

    /* Exercise all byte counts and all four source/destination alignments.
     * The first and last four bytes provide room for guard checks. */
    for (size_t n = 0; n <= 600U; ++n)
    {
        for (size_t src_offset = 0; src_offset < 4U; ++src_offset)
        {
            for (size_t dst_offset = 0; dst_offset < 4U; ++dst_offset)
            {
                const unsigned char *src = source + src_offset;
                unsigned char *dst = destination + 1U + dst_offset;
                memset(destination, 0xA5, sizeof(destination));
                assert(mb_memcpy(dst, src, n) == dst);
                assert(memcmp(dst, src, n) == 0);
                assert(memcmp(source, saved_source, sizeof(source)) == 0);
                for (size_t i = 0; i < 1U + dst_offset; ++i)
                    assert(destination[i] == 0xA5U);
                for (size_t i = 1U + dst_offset + n;
                     i < sizeof(destination); ++i)
                    assert(destination[i] == 0xA5U);
                ++cases;
            }
        }
    }
    printf("Memory copy: %u length/alignment cases passed\n", cases);
    return 0;
}
