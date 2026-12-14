# MiniBoot-Linux — Architecture

Status: Labs 1.1 and 1.2 complete (developer hardware verification); Lab 1.3 complete as a development milestone (positive validation/loading hardware verification; regression follow-ups open). Stage 2 independent runtime execution pending.

## Target and goals
STM32F429I-DISC1, Cortex-M4 without MMU. Learn independent loading, U-Boot startup, Global Data, relocation and no-MMU Linux.

## Boot paths
```
Reset -> MiniBoot (internal Flash, internal SRAM)
             |-> bare-metal payload (SDRAM)
             |-> educational Mini U-Boot
             |-> adapted real U-Boot -> Linux
             |-> direct Linux
```
These are alternative configurations; simultaneous Flash residency is not assumed. Native STM32F429 U-Boot normally boots without SPL; second-stage integration is experimental.

## Stage responsibilities
Stage 1 owns its vector table, stack, .data copy and .bss zeroing. Board clock, FMC SDRAM and executable MPU configuration implemented. Image validation/loading implemented; payload-specific handoff is next.
Stage 2 is independently linked for SDRAM. Its initialized sections are placed by the loader; startup clears its own .bss and establishes runtime state. It does not need to know persistent Flash storage addresses. No self-relocation is required for a load at the linked address.
Each payload has its own entry contract; Linux and U-Boot are not assumed to use a bare-metal vector-table handoff.

## Repository and build
- bootloader/arch/arm/cortex-m4/: startup and future handoff.
- bootloader/board/stm32f429i-disc1/: linker and board initialization.
- bootloader/common/: main.c coordinator, image.c validator and loader.c loader.
- bootloader/drivers/ and lib/: reusable drivers and utilities.
- payloads/baremetal/: independent Stage 2 test.
- payloads/mini-uboot/: future GD and relocation experiments.
- third_party/, configs/, patches/: future pinned upstream dependencies.
- Root Makefile orchestrates recursive component builds with exported absolute ROOT_DIR and BUILD_DIR, and ARCH/SOC/BOARD configuration.
- bootloader/Makefile and payloads/baremetal/Makefile own independent source lists, flags, object/dependency paths, linker scripts, MAP files and clean targets.
- mk/toolchain.mk shares toolchain settings; TOOLCHAIN_PATH and CROSS_COMPILE use conditional defaults. Component flags/rules remain local; no mk/common.mk yet.
- `make bootloader` produces build/bootloader/miniboot.elf, .bin and .map.
- `make payload` (singular; PAYLOAD defaults to baremetal) invokes the selected payload Makefile. Only baremetal is implemented. Standalone builds: `make -C bootloader`, `make -C payloads/baremetal`.
- `make all` (default) dispatches bootloader, payload and image. Use serial builds for now: root payload and image targets can race in parallel recursive builds. `make flash_bl` delegates to bootloader/Makefile; do not execute without approval.
- Payload artifact paths restored in commit 38c16614fb8745a276beec0414ea4c9b2930a168: `make payload` produces build/payloads/baremetal/payload.elf, .bin and .map alongside component objects and dependencies. Component clean removes only build/payloads/baremetal/; the previous sibling-file wildcard is removed. Run a project clean once when migrating from the old layout to remove stale sibling artifacts. Final build verification developer-confirmed.
- build/ remains ignored. Clean rebuild and checksum verification were developer-confirmed; raw logs unavailable.

## Verified Stage 1 sequence
Reset -> MSP from vector table -> reset_handler (sets SP and VTOR, DSB/ISB) -> copy .data Flash to SRAM -> zero .bss -> main() -> clock_init() -> memory_init() -> mpu_configure_sdram() -> image_validate() -> image_load() -> park(). Fail-stop on any error.
Soft-float ABI, no heap, 4 KiB stack. Clock, SDRAM and MPU setup implemented; no Stage 2 handoff yet.

## Board clock subsystem (Lab 1.2.2)

- Source: [c76d1b9](https://github.com/ddhuy/MiniBoot-Linux/commit/c76d1b9cb6ca05459b4d8f693d5925ba54a3a709). Board-specific clock.c is compiled by bootloader/Makefile; custom volatile RCC/PWR/FLASH register prefixes have compile-time offset/size assertions.
- One-time initialization after C runtime and before timing-dependent peripherals. HSI nominal 16 MHz; M=16, N=336, P=2, Q=7; SYSCLK/HCLK 168 MHz, PCLK1 42 MHz, PCLK2 84 MHz, PLLQ nominal 48 MHz (USB accuracy not established).
- HSI selection, prescaler verification, PWR gate, all PLLs off check, Scale 1, Flash 5 WS and ART enables, PLL configuration readback, PLLRDY/VOSRDY, then SW request and SWS confirmation. Clock rates published only after success. Bounded iteration polling, global clock_status, fail-stop on error; no runtime reconfiguration or fallback.
- Public clock_get_sysclk_hz(), clock_get_hclk_hz(), clock_get_pclk1_hz(), clock_get_pclk2_hz() expose nominal rates. FMC /2 (84 MHz nominal) configured and tested. See [Lab 1.2 evidence](labs/lab02/NOTES.md).

## Stage 2 implementation (Lab 1.1.5)
Source commit 15b963225d187b1e84a82727f19da2937dd3cb8f. Software entry assumes privileged Thread mode using MSP and initialized executable SDRAM. Startup sets SP and VTOR, executes DSB/ISB, preserves initialized .data, clears BSS and calls main. The expected success marker is 0x600D0002; not yet observed on hardware. Explicit PHDRS separates RX code and RW data in ELF; these flags do not configure MPU permissions. Raw image measured 596 bytes in developer inspection before final commit; final build verification developer-confirmed in 1.1.6; exact rebuilt size not supplied.

See [memory layout](MEMORY_LAYOUT.md), [boot protocol](BOOT_PROTOCOL.md), [lab requirements](labs/lab01/README.md), and [evidence](labs/lab01/NOTES.md).

## SDRAM/MPU and image tooling

Lab 1.2 source 107bb9e2b7eb3053fd02013aeb4090e65e649139: board memory.c routes 38 AF12 pins, enables GPIO B–G and FMC, supplies bank-2 timing configuration; reusable GPIO/SDRAM drivers; MPU region 0 maps 8 MiB at 0xD0000000 as executable Normal non-cacheable full-access memory. At the Lab 1.2 milestone main parked after initialization; current main also validates and loads. Diagnostics start at -100. Reference destructive tests and returning Thumb function were verified before removal. See lab02 notes.

Lab 1.3 source 442c2627f8572f350f5a85bab249b233e832952b: image.h specifies MBI1 V1; lib/crc32.c is generic CRC-32/ISO-HDLC; tools/mkimage.py packages the bare-metal BIN. Root `make image` delegates to payload Makefile; child image target now depends on BIN. At e913ce440ce981572053a3bc3ec150820e38c578, image.c publishes validated metadata only on success; loader.c checks address, size and overlap, calls mb_memcpy, DSB and destination CRC32. lib/mem.c is reusable; loader_internal.h exposes image_load_into for host testing. main.c preserves separate error domains and parks on failure or successful load. No execution handoff yet. Parsing, validation, copying and CPU handoff are distinct responsibilities. See [Lab 1.3](labs/lab03/README.md).
