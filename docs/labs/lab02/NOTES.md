# Lab 1.2 — Learning and verification notes

## 1.2.1 Clock theory
HSI nominal 16 MHz; PLL input = HSI/M, VCO = input*N, outputs VCO/P and VCO/Q. AHB/APB dividers, clock gating, SW request vs SWS status, voltage scaling and Flash wait states. Prepare voltage/Flash/prescalers before raising clock frequency. Developer answered clock and wait-state exercises correctly after clarification.

## 1.2.2 Clock implementation — completed 2026-12-03
Reviewed source commit [c76d1b9](https://github.com/ddhuy/MiniBoot-Linux/commit/c76d1b9cb6ca05459b4d8f693d5925ba54a3a709) (complete clock_init()). Reviewed clock.c, clock.h, main.c, RCC/PWR/FLASH headers and bootloader/Makefile. No blocking findings for one-time reset initialization on the tested board.

| Sublesson | Implementation |
| --- | --- |
| 1.2.2.1 | HSI enable and bounded HSIRDY polling |
| 1.2.2.2 | Select HSI, confirm SWS, AHB /1 APB1 /4 APB2 /2; prescaler readback |
| 1.2.2.3 | Enable PWR APB1 gate and readback |
| 1.2.2.4 | Verify all PLLs off, program Scale 1; defer VOSRDY until main PLL enabled |
| 1.2.2.5 | Flash latency 5 WS at nominal 3.3 V; prefetch and Flash instruction/data caches |
| 1.2.2.6 | M=16 N=336 P=2 Q=7 HSI; masked PLLCFGR readback, PLLON, wait PLLRDY and VOSRDY |
| 1.2.2.7 | Select PLL, bounded SWS polling, publish nominal rates, fail-stop in main on error |

PLL input 1 MHz nominal, VCO 336 MHz, P output 168 MHz, Q output 48 MHz nominal. PLLP /2 encoded as zero. PLL mask 0x0F437FFF, value 0x07005410, reserved reset bit 29 preserved to give 0x27005410. Flash ART caches do not cache external SDRAM. No USB accuracy or physical frequency measurement claimed.

### Review resolution
Earlier wrong-register writes/reads (CFGR vs PLLCFGR, CR.PLLRDY, PWR.CSR.VOSRDY), incorrect Flash field mask, VOS mask usage, missing PLL readback and auxiliary PLL checks, and signed timeout counter corrected. Final commit adds prescaler readback, documents one-time getter contract, and makes clock_status global. Makefile includes board clock.c and header dependencies. Private rates object has four uint32_t fields. Nonblocking: comments incomplete; encoding macros truncate out-of-range arguments rather than validate; keep fixed configuration and published rates synchronized; use only legal latency encodings; timeout budgets are iterations not calibrated time. HSI reference tolerance and margin at nominal 1 MHz PLL input should be checked for production use; 2 MHz reference is an alternative for later evaluation. No independent final build, fault injection, frequency measurement or flash performed by reviewer.

### Actual committed error codes
| Code | Meaning |
| --- | --- |
| 0 | Success |
| -1 | HSI ready timeout |
| -2 | HSI selection timeout |
| -3 | Prescaler mismatch |
| -4 | PLL active |
| -5 | VOS mismatch |
| -6 | Flash latency mismatch |
| -7 | PLL configuration mismatch |
| -8 | PLL ready timeout |
| -9 | VOS ready timeout |
| -10 | PLL selection timeout |

### Developer hardware evidence (before final minor source refinements)
```
(gdb) x/wx 0x40023800
0x40023800: 0x03008883
(gdb) x/wx 0x40023804
0x40023804: 0x27005410
(gdb) x/wx 0x40023808
0x40023808: 0x0000940a
(gdb) x/wx 0x40023840
0x40023840: 0x10000000
(gdb) x/wx 0x40007000
0x40007000: 0x0000c000
(gdb) x/wx 0x40007004
0x40007004: 0x00004000
(gdb) x/wx 0x40023C00
0x40023c00: 0x00000705
(gdb) p clock_status
$1 = 0
(gdb) p rates
$2 = {sysclk = 168000000, hclk = 168000000,
  pclk1 = 42000000, pclk2 = 84000000}
(gdb) p/x data_test
$3 = 0x12345678
(gdb) p/x bss_test
$4 = 0x0
```
Developer subsequently confirmed rodata_test = 0xABCDEF12 and boot_status = 0x600D600D. All required register/runtime checks pass; runtime tests occur before clock_init, so not a high-frequency stress test. SWS=10 confirms PLL selected; HSI-derived rates nominal, not physically measured. PWR CSR was zero before enabling PLL and 0x4000 afterward. GDB evidence predates final prescaler readback/global diagnostic/comment changes; no fresh log tied to exact committed hash supplied. Optional MCO measurement deferred until GPIO and board routing are checked.

### Quiz record
Clock integration quiz B correct: PLLRDY does not imply SYSCLK selection; poll SWS with a bounded budget. Flash quiz B and bonuses correct (prefetch anticipates instruction lines, caches reuse data; ART limited to Flash). PLL implementation accepted by developer register verification; no separate PLL quiz response recorded.

## 1.2.3.1 — SRAM versus DRAM (theory passed)
Quiz B: charge leakage without refresh can corrupt powered DRAM. Bonus 1 correct: cross-coupled inverter feedback retains SRAM state while powered. Bonus 2 correct: destructive DRAM cell sensing requires restoration. Bonus 3 correct: configured FMC automatically issues periodic refresh, not periodic CPU interrupt software. At this theory milestone no SDRAM driver code or hardware tests had yet been performed.

Original next lesson was 1.2.3.2 rows, columns and banks; subsequently deferred by agreement. Teaching baseline ISSI IS42S16400J (64 Mbit, 4 banks, 4096 rows/bank, 256 columns/row, x16) identified in board schematic during lesson; verify actual board part and speed grade before timing calculations. See [ISSI datasheet](https://www.issi.com/WW/pdf/42-45S16400J.pdf).

## Accelerated Lab 1.2 acceptance (December 2026)

Reference port based on my-stm32 Lab 4. Developer GDB checkpoint 1: boot_status=0x600D600D, clock_status=memory_status=memtest_status=0, lab_progress=4, memory_failure={test=NULL,address=0,expected=0,actual=0}; RCC AHB1ENR=0x0010007E, AHB3ENR=1; FMC SDCR1=0x00001AD0, SDCR2=0x000001D4, SDTR1=0x0F2F6FFF, SDTR2=0x01F1F361, SDCMR=0x00046000, SDRTR=0xA18, SDSR=0. Masked configured fields match target. 8 column/12 row bits, x16, four banks, CAS3, SDCLK HCLK/2, read burst enabled, pipe0; TMRD/TXSR/TRAS/TRC/TWR/TRP/TRCD=2/7/4/7/2/3/2 cycles; refresh COUNT=1292. Full 8 MiB data/address/byte-lane/device/retention tests passed.

Checkpoint 2: lab_progress=6; all init/memory/MPU/execute status values zero; execute_result=42. MPU TYPE=0x800, CTRL=5, RNR=0, RBAR=0xD0000000, RASR=0x0308002D. SDRAM halfwords 0x202A,0x4770 disassemble to movs r0,#42; bx lr. Returning call, not a handoff.

Developer integrated Lab 1.2-only patch and confirmed verification; commit 107bb9e2b7eb3053fd02013aeb4090e65e649139. Current main parks after clock/memory/MPU; no LAB_CHECKPOINT or destructive/execution tests in normal flow. Reviewed current board memory.c, memory_map.h, mpu.c and main.c at 442c2627f8572f350f5a85bab249b233e832952b. Exact simplified-build GDB log not supplied. No exhaustive temperature/voltage reliability, calibrated frequency or fault injection claimed. Lab complete with remaining detailed SDRAM theory deferred.
