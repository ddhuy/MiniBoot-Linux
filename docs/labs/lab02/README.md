# Lab 1.2 — SDRAM initialization and memory layout

## Objectives
Configure board clocks, understand SDRAM and FMC, initialize and verify external memory, establish executable Normal memory attributes, and execute a small test function from SDRAM. Full image loading and handoff are later labs.

| Lesson | Topic | Status |
| --- | --- | --- |
| 1.2.1 | System clock architecture | Complete |
| 1.2.2 | Clock implementation | Complete (developer hardware evidence) |
| 1.2.3 | SDRAM architecture and FMC | Accelerated; remaining theory deferred |
| 1.2.4 | SDRAM driver | Complete (hardware verified) |
| 1.2.5 | Data, address and capacity tests | Complete (hardware verified) |
| 1.2.6 | MPU executable Normal memory | Complete (hardware verified) |
| 1.2.7 | Execute small SDRAM function | Complete (hardware verified) |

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

## Acceptance and remaining limitations
Lab accepted on developer hardware evidence: bank 2 at 0xD0000000, 8 MiB, nominal SDCLK 84 MHz, full memory/retention tests and returning Thumb function. Simplified integration verified by developer, checkpoint tests removed. Physical part/speed/temperature marking, measured frequency, exhaustive reliability and failure injection remain unverified. Unchecked theory items above are deferred, not failures. Original mentoring resumes at Lab 1.3.

See [notes](NOTES.md), [architecture](../../ARCHITECTURE.md), [memory layout](../../MEMORY_LAYOUT.md) and [RM0090](https://www.st.com/resource/en/reference_manual/dm00031020.pdf).
