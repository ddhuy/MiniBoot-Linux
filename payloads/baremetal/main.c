#include <stdint.h>

/* Expected in .data */
volatile uint32_t data_test = 0x87654321U;

/* Expected in .bss */
volatile uint32_t bss_test;

/* Expected in .rodata */
const uint32_t rodata_test = 0xCAFEBABEU;

/* Expected in .bss */
volatile uint32_t boot_status;


/* Experiment B: a controlled SVC after successful C runtime checks. */
#define MMIO32(addr) (*(volatile uint32_t *)(uintptr_t)(addr))
#define SYST_CSR   MMIO32(0xE000E010U)
#define SCB_ICSR   MMIO32(0xE000ED04U)
#define SCB_VTOR   MMIO32(0xE000ED08U)
#define SCB_CCR    MMIO32(0xE000ED14U)
#define SCB_SHCSR  MMIO32(0xE000ED24U)
#define NVIC_ISER  ((volatile uint32_t *)(uintptr_t)0xE000E100U)
#define NVIC_ISPR  ((volatile uint32_t *)(uintptr_t)0xE000E200U)
#define NVIC_IABR  ((volatile uint32_t *)(uintptr_t)0xE000E300U)
#define SDRAM_BASE UINT32_C(0xD0000000)
#define EXC_RETURN_THREAD_MSP UINT32_C(0xFFFFFFF9)
#define XPSR_T (UINT32_C(1) << 24)
#define XPSR_STACKALIGN (UINT32_C(1) << 9)
#define SVC_NOT_RUN (-100)
#define SVC_RUNNING (-101)

extern const uint8_t __stack_limit[], __estack[];
extern const uint8_t svc_resume[];
void svc_handler(void);
void svc_trigger(void);

struct exception_frame
{
    uint32_t r0, r1, r2, r3, r12, lr, pc, xpsr;
};
_Static_assert(sizeof(struct exception_frame) == 32U,
               "Unexpected basic exception frame size");

volatile int svc_test_status;
volatile uint32_t svc_count, svc_ipsr, svc_vtor;
volatile uint32_t svc_frame_addr, svc_exc_return, svc_frame_valid;
volatile uint32_t svc_stacked_pc, svc_stacked_lr, svc_stacked_xpsr;
volatile uint32_t svc_msp_before, svc_msp_after, svc_ipsr_after;
volatile uint32_t svc_primask_after;

#define READ_SPECIAL(name)                                      \
    static inline uint32_t read_##name(void)                     \
    {                                                           \
        uint32_t value;                                         \
        __asm__ volatile ("mrs %0, " #name : "=r"(value));        \
        return value;                                           \
    }
READ_SPECIAL(ipsr)
READ_SPECIAL(control)
READ_SPECIAL(primask)
READ_SPECIAL(basepri)
READ_SPECIAL(faultmask)
#undef READ_SPECIAL

void svc_handler_c(const volatile struct exception_frame *frame,
                   uint32_t exc_return);

void svc_handler_c(const volatile struct exception_frame *frame,
                   uint32_t exc_return)
{
    svc_count++;
    svc_ipsr = read_ipsr();
    svc_vtor = SCB_VTOR;
    svc_frame_addr = (uint32_t)(uintptr_t)frame;
    svc_exc_return = exc_return;
    svc_frame_valid = 0U;

    /* Only inspect a basic Thread/MSP frame inside our stack reservation. */
    if (exc_return != EXC_RETURN_THREAD_MSP ||
        svc_frame_addr < (uintptr_t)__stack_limit ||
        svc_frame_addr > (uintptr_t)__estack - sizeof(*frame) ||
        (svc_frame_addr & 7U) != 0U)
        return;

    svc_stacked_pc = frame->pc;
    svc_stacked_lr = frame->lr;
    svc_stacked_xpsr = frame->xpsr;
    svc_frame_valid = 1U;
}

static int svc_check_environment(void)
{
    if (read_ipsr() != 0U || read_control() != 0U)
        return -1;
    if (read_primask() != 1U || read_basepri() != 0U ||
        read_faultmask() != 0U)
        return -2;
    if (SCB_VTOR != SDRAM_BASE ||
        MMIO32(SDRAM_BASE + 11U * 4U) != (uint32_t)(uintptr_t)svc_handler)
        return -3;
    if ((SYST_CSR & 3U) != 0U)
        return -4;
    for (unsigned i = 0; i < 3U; ++i)
    {
        if ((NVIC_ISER[i] | NVIC_ISPR[i] | NVIC_IABR[i]) != 0U)
            return -5;
    }
    if ((SCB_ICSR & UINT32_C(0x14000000)) != 0U)
        return -6;
    if ((SCB_SHCSR & UINT32_C(0x0000F000)) != 0U)
        return -7;
    /* Hardware must align the exception stack for the C handler. */
    if ((SCB_CCR & (1U << 9)) == 0U)
        return -8;
    return 0;
}

static int svc_test(void)
{
    int status = svc_check_environment();
    if (status != 0)
        return status;

    /* Stage 1 starts no interrupt-driven peripherals or DMA. Only SVC
     * is intentionally activated during this small unmasked window. */
    svc_trigger();
    svc_ipsr_after = read_ipsr();
    svc_primask_after = read_primask();

    if (svc_count != 1U)
        return -10;
    if (svc_ipsr != 11U)
        return -11;
    if (svc_vtor != SDRAM_BASE)
        return -12;
    if (svc_exc_return != EXC_RETURN_THREAD_MSP)
        return -14;
    if (svc_frame_valid != 1U)
        return -13;
    if (svc_msp_before != svc_msp_after ||
        svc_msp_before > (uintptr_t)__estack ||
        svc_msp_before < (uintptr_t)__stack_limit ||
        (svc_msp_before & 3U) != 0U)
        return -15;
    if (svc_ipsr_after != 0U || svc_primask_after != 1U ||
        read_control() != 0U || read_basepri() != 0U ||
        read_faultmask() != 0U)
        return -16;
    if (svc_stacked_pc != (uint32_t)(uintptr_t)svc_resume)
        return -17;
    if ((svc_stacked_xpsr & XPSR_T) == 0U ||
        (svc_stacked_xpsr & 0x1FFU) != 0U)
        return -18;

    /* STKALIGN can add one word above the eight-word basic frame. */
    const uint32_t padding = (svc_stacked_xpsr & XPSR_STACKALIGN) ? 4U : 0U;
    if (svc_msp_before < svc_frame_addr ||
        svc_msp_before - svc_frame_addr != sizeof(struct exception_frame) + padding ||
        padding != (svc_msp_before & 4U))
        return -19;
    return 0;
}


/**
 * 
 */
int main(void)
{
    svc_test_status = SVC_NOT_RUN;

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
        svc_test_status = SVC_RUNNING;
        svc_test_status = svc_test();
    }

    while (1) {
    }
}
