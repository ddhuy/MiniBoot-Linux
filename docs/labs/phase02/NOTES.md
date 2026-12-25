# Phase 2 — Native U-Boot startup evidence

Status: coursework complete 2026-12-25; examination 85/100, mastery follow-up open. Developer elected to proceed to Phase 3. No source changes or new hardware tests in this documentation milestone.

## Lab 2.1 — Native boot

Developer local build: upstream U-Boot v2025.04, commit 34820924edbc4ec7803eb89d9852f4b870fa760a, stm32f429-discovery_defconfig, ARCH=arm, CROSS_COMPILE=arm-none-eabi-. Local source third_party/u-boot, output build/u-boot. Remote repository still contains placeholder, not a pinned gitlink. Local submodule staging/commit not confirmed.

Configuration: CONFIG_CPU_V7M=y, CONFIG_TEXT_BASE=0x08000000, CONFIG_CUSTOM_SYS_INIT_SP_ADDR=0x10010000, CONFIG_SYS_MALLOC_LEN=0x0200000, CONFIG_DEFAULT_DEVICE_TREE="stm32f429-disco". No SPL in this native configuration.

Developer UART: U-Boot 2025.04, DRAM 8 MiB, Flash 2 MiB, 73 devices and 11 uclasses, separate devicetree, serial@40011000, default environment after bad CRC warning. Prompt reached; no saveenv performed in lesson. Native firmware replaced MiniBoot on board.

bdinfo: DRAM 0x90000000 size 0x00800000, relocaddr 0x907CA000, reloc off 0x887CA000, fdt_blob 0x905C2CD0, sp start 0x905C2CB0, early malloc usage 0xF34/0x2000. GDB halted at relocated command loop: PC 0x907D85BA, SP 0x905C2B68, R9 0x905C7EF0. These confirm relocated execution and SDRAM stack/GD pointer convention; GD contents not inspected. Actual FMC remap mechanism not yet verified.

## Lab 2.2 — ELF and linker layout

Developer ELF entry 0x08000000; nm _start=0x08000000, reset=0x080003FD, _main=0x080006E1 (Thumb instruction addresses even). First BIN words 0x10010000 0x080003FD 0x080006D9 0x080006C1. Generated linker script ENTRY(_start), .vectors and start.o in .text, remaining code .text_rest, rodata/data/lists, __image_copy_end before .rel.dyn, .bss ADDR(.rel.dyn) (OVERLAY). Hardware reset does not use ELF entry. BIN offsets preserve LMA spacing; overlap avoids a stored gap and a runtime gap. Copy and address fixups are separate operations.

Reported size text=142888 data=5828 bss=0 total=148716; BIN=169580 bytes. Actual readelf section flags, symbol boundaries, map, linker command, DTB/nodtb sizes and reason for bss=0 deferred; do not infer exact copy or runtime span from these totals. Appended control DTB serves U-Boot; Linux DTB is a separate boot concern.

## Labs 2.3–2.4 — Startup architecture

Study sequence: reset -> _main -> aligned CCM stack -> board_init_f_alloc_reserve (calculates boundary) -> SP update -> R9 pointer -> board_init_f_init_reserve (initializes GD and allocator metadata) -> board_init_f (hardware and reservations) -> switch SP and R9 to SDRAM -> relocate_code -> vector/runtime setup and BSS clearing -> board_init_r. This is conceptual source study; exact local disassembly and intermediate hardware states were not collected. Relevant upstream paths: arch/arm/cpu/armv7m/start.S, arch/arm/lib/crt0.S, common/init/board_init.c, common/board_f.c, common/board_r.c, arch/arm/lib/relocate.S.

## Final examination

Open-ended, 10 questions, scores 9, 9.5, 8.5, 10, 9, 8, 9, 7.5, 9.5, 5 = 85/100. Threshold met numerically; follow-up unanswered. Corrections: PC even, BSS has memory size but no stored initialized bytes, normal runtime uses BSS, read-only access to initialized Flash data can work but writes cannot be assumed safe, GD reservation calculation is not initialization, SP/R9 switch precedes code relocation, control DTB is not necessarily Linux DTB. Interrupt safety cannot be inferred from same executable ownership.

Carry forward:
- Phase 3: R1 GD allocation vs initialization, actual GD size/address, early GDB trace.
- Phase 4: R2 runtime transition order, ELF size discrepancy and exact copy/BSS/DTB measurements; R3 interrupt-state inspection (PRIMASK/BASEPRI/FAULTMASK, NVIC enable/pending, SysTick, VTOR), early driver audit as necessary. No such interrupt snapshot collected yet.
- Phase 5: resolve inherited USART pending/enable and vector ownership scenario, define MiniBoot-to-U-Boot entry contract and preserve interrupt cleanup; revisit Phase 1 deferred regressions.
- Record local U-Boot dependency gitlink separately with developer approval.

Mentoring policy: open-ended questions only unless requested otherwise, final phase examination, no hints by default, explicit evidence and deferred items.
