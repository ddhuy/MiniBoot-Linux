#ifndef MINIBOOT_BARRIER_H
#define MINIBOOT_BARRIER_H

static inline void mb_dsb(void)
{
#if defined(__ARM_ARCH_7EM__)

    __asm__ volatile ("dsb sy" ::: "memory");

#elif defined(MB_HOST_TEST)

    __asm__ volatile ("" ::: "memory");

#else

#error "Unsupported architecture for mb_dsb()"

#endif
}

#endif /* MINIBOOT_BARRIER_H */