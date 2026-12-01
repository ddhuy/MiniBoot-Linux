#include <stdint.h>

/* Expected in .data */
volatile uint32_t data_test = 0x87654321U;

/* Expected in .bss */
volatile uint32_t bss_test;

/* Expected in .rodata */
const uint32_t rodata_test = 0xCAFEBABEU;

/* Expected in .bss */
volatile uint32_t boot_status;


/**
 * 
 */
int main(void)
{
    if (data_test != 0x87654321U)
    {
        boot_status = 1;
    }
    else if (bss_test != 0U)
    {
        boot_status = 2;
    }
    else if (*(const volatile uint32_t *)&rodata_test != 0xCAFEBABEU)
    {
        boot_status = 3;
    }
    else
    {
        boot_status = 0x600D0002U;
    }

    while (1) {
    }
}
