#include <clock.h>
#include <image.h>
#include <memory.h>
#include <mpu.h>
#include <stdint.h>

#define INIT_NOT_RUN (-100)

/* Expected in .data */
volatile uint32_t data_test = 0x12345678;
/* Expected in .bss */
volatile uint32_t bss_test;
/* Expected in .rodata */
const uint32_t rodata_test = 0xABCDEF12;
/* Expected in .bss */
volatile uint32_t boot_status;
/* Initialization diagnostics: 0 = success, negative = failure/not run. */
volatile int clock_status = INIT_NOT_RUN;
volatile int memory_status = INIT_NOT_RUN;
volatile int mpu_status = INIT_NOT_RUN;

/* Preserve failure diagnostics and original Flash stack/vector ownership. */
static void park(void) __attribute__((noreturn));
static void park(void) { for (;;) { __asm volatile("nop"); } }


/**
 *
 */
int main (void)
{
    if (data_test != 0x12345678U)
    {
        boot_status = 1;
    }
    else if (bss_test != 0U)
    {
        boot_status = 2;
    }
    /* A volatile access forces a read while the object remains const. */
    else if (*(const volatile uint32_t *)&rodata_test != 0xABCDEF12U)
    {
        boot_status = 3;
    }
    else
    {
        boot_status = 0x600D600DU;
    }


    if (boot_status != 0x600D600DU)
        park();

    clock_status = clock_init();
    if (clock_status != 0)
        park();

    memory_status = memory_init();
    if (memory_status != 0)
        park();

    mpu_status = mpu_configure_sdram();
    if (mpu_status != 0)
        park();

    /* SDRAM is ready for Lab 1.3. No image loading or handoff yet. */
    park();
}
