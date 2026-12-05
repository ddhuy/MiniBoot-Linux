#ifndef MINIBOOT_SDRAM_H
#define MINIBOOT_SDRAM_H
#include <stdint.h>
#include <stdbool.h>

/* Bank 2 only. Board must enable GPIO/FMC clocks and configure pins. */
struct sdram_config {
    uint32_t column_bits, row_bits, cas_latency, read_pipe;
    bool read_burst;
    uint32_t tmrd, txsr, tras, trc, twr, trp, trcd;
    uint32_t refresh_count, powerup_delay_loops;
};
/* Fixed x16, four internal banks, SDCLK=HCLK/2. Returns 0 or negative error. */
int sdram_init(const struct sdram_config *cfg);
bool sdram_refresh_ok(void);
#endif
