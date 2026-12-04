# Lab 1.1 — Two-stage architecture, VMA/LMA and linker scripts

## Objectives
Understand independent linking, physical storage vs LMA vs VMA, Flash/SRAM/SDRAM ownership, and conventional C runtime initialization. Build independently linked Stage 1 and Stage 2 images.

## Lessons
| Lesson | Topic | Status |
| --- | --- | --- |
| 1.1.1 | Two-stage boot architecture | Complete |
| 1.1.2 | Flash, SRAM and SDRAM layout | Complete |
| 1.1.3 | Storage address, VMA and LMA | Complete |
| 1.1.4 | Stage 1 linker script and startup | Complete |
| 1.1.5 | Stage 2 linker script and startup | Complete (artifact verified) |
| 1.1.6 | Independent compilation and verification | Complete (developer-confirmed verification) |

## Stage 1 requirements (met)
- Flash XIP from 0x08000000, partition 128 KiB; internal SRAM 192 KiB.
- 4 KiB stack at top of SRAM, no heap; linker overlap and alignment checks.
- Retained vector table, Thumb entry, default and weak core handlers, explicit VTOR with barriers.
- Copy .data from Flash LMA to SRAM VMA, clear .bss, call main.
- Software floating-point ABI, freestanding compilation.
- Build ELF, BIN and MAP under build/bootloader/.
- Verify sections, segments, symbols, runtime values, vector table, VTOR and active BSS clearing.

## Build and inspect
```sh
make bootloader
arm-none-eabi-objdump -h build/bootloader/miniboot.elf
arm-none-eabi-readelf -lW build/bootloader/miniboot.elf
arm-none-eabi-nm -n build/bootloader/miniboot.elf
arm-none-eabi-size build/bootloader/miniboot.elf
```
Use installed toolchain prefix as needed. make flash_bl programs the board via OpenOCD; execute only with developer approval.

## Stage 2 requirements (met at artifact level)
- Independently link SDRAM at 0xD0000000, 8 MiB, 4 KiB stack, no heap.
- Initialized sections VMA=LMA, NOLOAD BSS, explicit RX/RW PHDRS; linker assertions and image boundary symbols.
- Independent vector table, Thumb entry, VTOR/barriers, BSS clear without .data copy.
- Runtime test expects 0x600D0002 (not yet run on board).
- Developer verified ELF sections, segments, symbols, raw BIN size (596 bytes), vectors and initializers.

## Payload build and inspect
The original payload artifact paths are restored in commit 38c16614fb8745a276beec0414ea4c9b2930a168. Run a project-wide `make clean` once before rebuilding to remove stale sibling artifacts from the earlier layout. Confirm BUILD_DIR points to the intended generated directory first.
```sh
make payload
arm-none-eabi-objdump -h build/payloads/baremetal/payload.elf
arm-none-eabi-readelf -lW build/payloads/baremetal/payload.elf
arm-none-eabi-nm -n build/payloads/baremetal/payload.elf
arm-none-eabi-size build/payloads/baremetal/payload.elf
wc -c build/payloads/baremetal/payload.bin
od -An -tx4 -N8 build/payloads/baremetal/payload.bin
od -An -tx4 -j 0x24c -N8 build/payloads/baremetal/payload.bin
```
Offsets are specific to the inspected build; rederive if layout changes. Do not flash or execute Stage 2 yet.

## Build verification record
Lesson 1.1.6: recursive build refactor reviewed at b34e92a. Payload TARGET restored to $(BUILD_DIR)/payloads/baremetal/payload and broad clean wildcard removed in 38c1661. Each component owns its output directory; developer confirmed final verification; raw logs not supplied.

### Verification checklist (historical; developer confirmed completion, raw logs not supplied)
- Clean-build root targets `make bootloader` and `make payload` separately, then `make all` and `make -j8 all` from clean states.
- Verify standalone builds with `make -C bootloader` and `make -C payloads/baremetal`; check that component clean targets leave the other component untouched.
- Compare raw BIN SHA-256 before/after refactor (if baseline recorded) and independent/combined builds; record measured sizes and artifact paths.
- Verify no compilation/linking on repeated up-to-date `make all` (recursive dispatch messages are normal).
- Simulate source and linker changes with child-local commands, e.g. `make -C bootloader -n -W common/main.c all`, `make -C payloads/baremetal -n -W main.c all`, and `make -C payloads/baremetal -n -W linker.ld all`. Root -W with root-relative filenames does not reliably simulate child dependencies.
- Check both ELF program headers and raw vectors, including final payload .isr_vector alignment (expected 2**9).
- No flashing or Stage 2 execution required.

 SDRAM initialization/MPU setup (1.2), image format/CRC (1.3), and integrated handoff (1.4) are outside this lab.

See [architecture](../../ARCHITECTURE.md), [memory layout](../../MEMORY_LAYOUT.md), [boot protocol](../../BOOT_PROTOCOL.md) and [results](NOTES.md).
