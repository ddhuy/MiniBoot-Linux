#include <boot.h>
#include <clock.h>
#include <image.h>
#include <memory.h>
#include <memory_map.h>
#include <mpu.h>
#include <loader.h>
#include <stdint.h>

#define INIT_NOT_RUN (-100)


/* Initialization diagnostics: 0 = success, negative = failure/not run. */
volatile int clock_status = INIT_NOT_RUN;
volatile int memory_status = INIT_NOT_RUN;
volatile int mpu_status = INIT_NOT_RUN;

/* Preserve failure diagnostics and original Flash stack/vector ownership. */
static void park(void) __attribute__((noreturn));
static void park(void) { for (;;) { __asm volatile("nop"); } }

/**/
volatile int image_status = INIT_NOT_RUN;
/**/
struct image_info validated_image;
/**/
volatile int loader_status = INIT_NOT_RUN;
volatile int boot_check_status = INIT_NOT_RUN;
volatile int boot_irq_status = INIT_NOT_RUN;


/**
 *
 */
int main (void)
{
    clock_status = clock_init();
    if (clock_status != 0)
        park();

    memory_status = memory_init();
    if (memory_status != 0)
        park();

    mpu_status = mpu_configure_sdram();
    if (mpu_status != 0)
        park();

    image_status = image_validate(
        (const void *)(uintptr_t)MB_IMAGE_STORAGE_BASE,
        MB_IMAGE_STORAGE_SIZE,
        &validated_image
    );
    if (image_status != IMAGE_OK)
        park();

    loader_status = image_load(&validated_image);
    if (loader_status != LOADER_OK)
        park();

    boot_check_status = boot_check_baremetal(&validated_image);
    if (boot_check_status != BOOT_OK)
        park();

    boot_irq_status = boot_prepare_interrupts();
    if (boot_irq_status != BOOT_OK)
        park();

    /* Interrupt environment prepared. CPU handoff is not performed yet. */
    park();
}
