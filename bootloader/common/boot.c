#include <boot.h>
#include <barrier.h>
#include <handoff.h>
#include <image.h>
#include <memory_map.h>
#include <stdint.h>


static inline uint32_t read_ipsr(void)
{
    uint32_t value;
    __asm__ volatile ("mrs %0, ipsr" : "=r"(value));
    return value;
}


static inline uint32_t read_control(void)
{
    uint32_t value;
    __asm__ volatile ("mrs %0, control" : "=r"(value));
    return value;
}


int boot_check_baremetal(const struct image_info *info)
{
    if (info == NULL)
        return BOOT_ERR_ARGUMENT;

    if (info->type != IMAGE_TYPE_BAREMETAL)
        return BOOT_ERR_TYPE;

    if (info->load_addr != MB_SDRAM_BASE)
        return BOOT_ERR_LOAD_ADDR;

    if (info->payload_size < MB_BAREMETAL_VECTOR_SIZE + 2U ||
        info->payload_size > MB_BAREMETAL_MAX_IMAGE_SIZE)
        return BOOT_ERR_SIZE;

    /* The fixed SDRAM stack top is already checked for alignment. */
    if (info->initial_msp != MB_SDRAM_END)
        return BOOT_ERR_MSP;

    /* Preserve the Thumb bit in the entry pointer; strip it only
     * for the instruction address bounds check. */
    if ((info->entry_addr & UINT32_C(1)) == 0U)
        return BOOT_ERR_ENTRY;

    const uint32_t reset_addr = info->entry_addr & ~UINT32_C(1);
    if (reset_addr < info->load_addr)
        return BOOT_ERR_ENTRY;

    const uint32_t entry_offset = reset_addr - info->load_addr;
    if (entry_offset < MB_BAREMETAL_VECTOR_SIZE ||
        entry_offset >= info->payload_size)
        return BOOT_ERR_ENTRY;

    if (info->payload_size - entry_offset < 2U)
        return BOOT_ERR_ENTRY;

    /* Require privileged Thread mode, MSP, no active FP context. */
    if (read_ipsr() != 0U)
        return BOOT_ERR_CONTEXT;

    if (read_control() != 0U)
        return BOOT_ERR_CONTROL;

    /* Read the actual destination vectors, not the Flash source. */
    const volatile uint32_t *vectors =
        (const volatile uint32_t *)(uintptr_t)info->load_addr;

    if (vectors[0] != info->initial_msp ||
        vectors[1] != info->entry_addr)
        return BOOT_ERR_VECTOR;

    return BOOT_OK;
}


/* Cortex-M4 core registers. Keep MMIO accesses volatile. */
#define MMIO32(addr) (*(volatile uint32_t *)(uintptr_t)(addr))
#define CORE_ICTR    MMIO32(0xE000E004U)
#define SYST_CSR     MMIO32(0xE000E010U)
#define SYST_RVR     MMIO32(0xE000E014U)
#define SYST_CVR     MMIO32(0xE000E018U)
#define SCB_ICSR     MMIO32(0xE000ED04U)
#define NVIC_ISER    ((volatile uint32_t *)(uintptr_t)0xE000E100U)
#define NVIC_ICER    ((volatile uint32_t *)(uintptr_t)0xE000E180U)
#define NVIC_ISPR    ((volatile uint32_t *)(uintptr_t)0xE000E200U)
#define NVIC_ICPR    ((volatile uint32_t *)(uintptr_t)0xE000E280U)
#define NVIC_IABR    ((volatile uint32_t *)(uintptr_t)0xE000E300U)

#define ICTR_INTLINESNUM_MASK  UINT32_C(0xF)
#define SYST_CSR_ENABLE       (UINT32_C(1) << 0)
#define SYST_CSR_TICKINT      (UINT32_C(1) << 1)
#define SYST_CSR_CLKSOURCE    (UINT32_C(1) << 2)
#define ICSR_PENDSTCLR        (UINT32_C(1) << 25)
#define ICSR_PENDSTSET        (UINT32_C(1) << 26)
#define ICSR_PENDSVCLR        (UINT32_C(1) << 27)
#define ICSR_PENDSVSET        (UINT32_C(1) << 28)
#define MB_NVIC_BANK_COUNT    3U

/* STM32F429 external IRQs 0..90, with IRQ 79 reserved. */
static const uint32_t irq_masks[MB_NVIC_BANK_COUNT] = {
    UINT32_MAX, UINT32_MAX, UINT32_C(0x07FF7FFF)
};

static inline uint32_t read_primask(void)
{
    uint32_t value;
    __asm__ volatile ("mrs %0, primask" : "=r"(value));
    return value;
}

static inline uint32_t read_basepri(void)
{
    uint32_t value;
    __asm__ volatile ("mrs %0, basepri" : "=r"(value));
    return value;
}

static inline uint32_t read_faultmask(void)
{
    uint32_t value;
    __asm__ volatile ("mrs %0, faultmask" : "=r"(value));
    return value;
}

int boot_prepare_interrupts(void)
{
    if (read_ipsr() != 0U)
        return BOOT_ERR_CONTEXT;
    if (read_control() != 0U)
        return BOOT_ERR_CONTROL;

    /* Reject a different NVIC layout before touching its register banks. */
    if ((CORE_ICTR & ICTR_INTLINESNUM_MASK) + 1U != MB_NVIC_BANK_COUNT)
        return BOOT_ERR_NVIC_LAYOUT;

    /* Keep configurable exceptions masked before clearing other masks. */
    __asm__ volatile ("cpsid i" ::: "memory");
    __asm__ volatile ("msr basepri, %0\n\tmsr faultmask, %0"
                      :: "r"(UINT32_C(0)) : "memory");
    __asm__ volatile ("isb sy" ::: "memory");

    /* Current Stage 1 does not start interrupt-driven peripherals or DMA.
     * Future drivers must quiesce their sources before this cleanup. */
    SYST_CSR = 0U;
    SYST_RVR = 0U;
    SYST_CVR = 0U;

    /* W1C: use assignment, never read-modify-write. */
    for (unsigned i = 0; i < MB_NVIC_BANK_COUNT; ++i)
        NVIC_ICER[i] = irq_masks[i];

    mb_dsb();

    for (unsigned i = 0; i < MB_NVIC_BANK_COUNT; ++i)
        NVIC_ICPR[i] = irq_masks[i];

    /* SysTick and PendSV are system exceptions, not external IRQs. */
    SCB_ICSR = ICSR_PENDSTCLR | ICSR_PENDSVCLR;

    mb_dsb();
    __asm__ volatile ("isb sy" ::: "memory");

    /* Check actual state, not the write-only clear commands. */
    if (read_primask() != 1U || read_basepri() != 0U ||
        read_faultmask() != 0U)
        return BOOT_ERR_IRQ_STATE;

    if ((SYST_CSR & (SYST_CSR_ENABLE | SYST_CSR_TICKINT |
                     SYST_CSR_CLKSOURCE)) != 0U ||
        SYST_RVR != 0U || SYST_CVR != 0U)
        return BOOT_ERR_IRQ_STATE;

    for (unsigned i = 0; i < MB_NVIC_BANK_COUNT; ++i)
    {
        if ((NVIC_ISER[i] | NVIC_ISPR[i] | NVIC_IABR[i]) != 0U)
            return BOOT_ERR_IRQ_STATE;
    }

    if ((SCB_ICSR & (ICSR_PENDSTSET | ICSR_PENDSVSET)) != 0U)
        return BOOT_ERR_IRQ_STATE;

    return BOOT_OK;
}

int boot_baremetal(const struct image_info *info)
{
    int status;

    /* Validate the image and CPU handoff prerequisites. */
    status = boot_check_baremetal(info);

    if (status != BOOT_OK)
        return status;

    /* Prepare the inherited interrupt environment. */
    status = boot_prepare_interrupts();

    if (status != BOOT_OK)
        return status;

    /* Transfer execution. This function never returns. */
    arch_handoff(
        info->initial_msp,
        info->entry_addr,
        info->load_addr
    );
}
