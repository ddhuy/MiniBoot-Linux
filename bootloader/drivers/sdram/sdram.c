/* Adapted from my-stm32/stm32f429_lab4/drivers/ram/stm32_sdram.c. */
#include "sdram.h"
#include "stm32f429/fmc.h"
#include <stddef.h>

#define FMC_POLL_LIMIT 1000000U
#define SDRAM_INIT_AUTOREFRESH 8U

static void spin(uint32_t n)
{
    while (n-- != 0U)
        __asm volatile("nop" ::: "memory");
}

static bool fmc_wait(void)
{
    uint32_t timeout = FMC_POLL_LIMIT;
    while ((FMC->SDSR & FMC_SDSR_BUSY) != 0U) {
        if (timeout == 0U)
            return false;
        --timeout;
    }
    return true;
}

static bool fmc_cmd(uint32_t cmd)
{
    if (!fmc_wait())
        return false;
    FMC->SDCMR = cmd | FMC_CMD_CTB2;
    /* Ensure the command write reaches the controller before polling BUSY. */
    __asm volatile("dsb" ::: "memory");
    return fmc_wait();
}

static bool timing_valid(uint32_t n) { return n >= 1U && n <= 16U; }

int sdram_init(const struct sdram_config *c)
{
    if (c == NULL || c->column_bits < 8U || c->column_bits > 11U ||
        c->row_bits < 11U || c->row_bits > 13U ||
        c->cas_latency < 2U || c->cas_latency > 3U || c->read_pipe > 2U ||
        !timing_valid(c->tmrd) || !timing_valid(c->txsr) ||
        !timing_valid(c->tras) || !timing_valid(c->trc) ||
        !timing_valid(c->twr) || !timing_valid(c->trp) ||
        !timing_valid(c->trcd) || c->twr + c->trcd < c->tras ||
        c->twr + c->trcd + c->trp < c->trc ||
        c->refresh_count < 42U || c->refresh_count > 0x1FFFU ||
        c->refresh_count == c->twr + c->trp + c->trc + c->trcd + 4U ||
        c->powerup_delay_loops == 0U)
        return -10;

    if (!fmc_wait())
        return -11;

    const uint32_t shared = FMC_SDCR_SDCLK_HCLK2 | FMC_SDCR_RPIPE(c->read_pipe) |
                            (c->read_burst ? FMC_SDCR_RBURST : 0U);
    const uint32_t geometry = FMC_SDCR_NC(c->column_bits) | FMC_SDCR_NR(c->row_bits) |
                              FMC_SDCR_MWID_16 | FMC_SDCR_NB_4 | FMC_SDCR_CAS(c->cas_latency);
    const uint32_t trc_trp = FMC_SDTR_TRC(c->trc) | FMC_SDTR_TRP(c->trp);
    const uint32_t other = FMC_SDTR_TMRD(c->tmrd) | FMC_SDTR_TXSR(c->txsr) |
                           FMC_SDTR_TRAS(c->tras) | FMC_SDTR_TWR(c->twr) |
                           FMC_SDTR_TRCD(c->trcd);

    /* Bank 2 geometry/timings in SDCR2/SDTR2; shared fields in bank 1. */
    FMC->SDCR[0] = (FMC->SDCR[0] & ~FMC_SDCR_SHARED_MASK) | shared;
    FMC->SDCR[1] = (FMC->SDCR[1] & ~FMC_SDCR_GEOMETRY_MASK) | geometry;
    FMC->SDTR[0] = (FMC->SDTR[0] & ~FMC_SDTR_SHARED_MASK) | trc_trp;
    FMC->SDTR[1] = (FMC->SDTR[1] & ~FMC_SDTR_OTHER_MASK) | other;
    if ((FMC->SDCR[0] & FMC_SDCR_SHARED_MASK) != shared ||
        (FMC->SDCR[1] & FMC_SDCR_GEOMETRY_MASK) != geometry ||
        (FMC->SDTR[0] & FMC_SDTR_SHARED_MASK) != trc_trp ||
        (FMC->SDTR[1] & FMC_SDTR_OTHER_MASK) != other)
        return -12;

    if (!fmc_cmd(FMC_CMD_CLK_ENABLE))
        return -13;
    spin(c->powerup_delay_loops); /* >= 100 us; board supplies conservative loop count. */
    if (!fmc_cmd(FMC_CMD_PALL))
        return -14;
    if (!fmc_cmd(FMC_CMD_AUTOREFRESH | FMC_SDCMR_NRFS(SDRAM_INIT_AUTOREFRESH)))
        return -15;

    /* Mode: burst length 1, sequential, CAS, standard, single write burst. */
    const uint32_t mode = (c->cas_latency << 4) | (1U << 9);
    if (!fmc_cmd(FMC_CMD_LOAD_MODE | FMC_SDCMR_MRD(mode)))
        return -16;

    /* Refresh interrupt disabled; clear an old error and program the count. */
    FMC->SDRTR = FMC_SDRTR_COUNT(c->refresh_count) | 1U;
    if ((FMC->SDRTR & (FMC_SDRTR_COUNT_MASK | FMC_SDRTR_REIE)) !=
        FMC_SDRTR_COUNT(c->refresh_count))
        return -17;
    if (!fmc_wait() || !sdram_refresh_ok() ||
        (FMC->SDSR & FMC_SDSR_MODES2_MASK) != 0U)
        return -18;
    __asm volatile("dsb" ::: "memory");
    return 0;
}

bool sdram_refresh_ok(void)
{
    return (FMC->SDSR & FMC_SDSR_RE) == 0U;
}
