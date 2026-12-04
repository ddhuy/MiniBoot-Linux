# Lab 1.2 — SDRAM initialization and memory layout

## Objectives
Configure board clocks, understand SDRAM and FMC, initialize and verify external memory, establish executable Normal memory attributes, and execute a small test function from SDRAM. Full image loading and handoff are later labs.

| Lesson | Topic | Status |
| --- | --- | --- |
| 1.2.1 | System clock architecture | Complete |
| 1.2.2 | Clock implementation | Complete (developer hardware evidence) |
| 1.2.3 | SDRAM architecture and FMC | In progress |
| 1.2.4 | SDRAM driver | Pending |
| 1.2.5 | Data, address and capacity tests | Pending |
| 1.2.6 | MPU executable Normal memory | Pending |
| 1.2.7 | Execute small SDRAM function | Pending |

## Clock implementation
Seven sublessons completed: RCC_CR, RCC_CFGR, RCC_APB1ENR, PWR_CR/CSR, FLASH_ACR, RCC_PLLCFGR, integration. Use fixed nominal HSI-derived clocks, no Over-drive; assume nominal 3.3 V supply. Verify readiness, prescalers and configuration before switching; publish rates only on success. Call once after C runtime and before timing-dependent peripherals.

## SDRAM theory sequence
- [x] 1.2.3.1 SRAM versus DRAM: feedback, capacitor, sense amplifier, destructive sensing/restoration, refresh, SDR versus DDR.
- [ ] 1.2.3.2 Rows, columns and banks.
- [ ] 1.2.3.3 ACTIVATE, READ, WRITE, PRECHARGE.
- [ ] 1.2.3.4 CAS latency and timing constraints.
- [ ] 1.2.3.5 Refresh.
- [ ] 1.2.3.6 FMC architecture and address mapping.
- [ ] 1.2.3.7 Initialization sequence.

## Remaining acceptance criteria
Confirm physical SDRAM part/speed grade and board routing; derive timings from datasheet and RM0090, configure GPIO/FMC, perform command sequence and refresh setup, verify data/address/capacity, configure executable MPU mapping and test a tiny function. Target non-remapped FMC bank 2 at 0xD0000000, 8 MiB; proposed SDCLK HCLK/2 = 84 MHz. Do not assume access or execution is valid before verification.

See [notes](NOTES.md), [architecture](../../ARCHITECTURE.md), [memory layout](../../MEMORY_LAYOUT.md) and [RM0090](https://www.st.com/resource/en/reference_manual/dm00031020.pdf).
