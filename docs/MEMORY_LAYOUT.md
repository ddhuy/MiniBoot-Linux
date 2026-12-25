# MiniBoot-Linux — Memory layout

## Initial design (not a final Linux layout)

All ranges use exclusive upper bounds.

| Region | Start | End | Size | Owner |
| --- | --- | --- | --- | --- |
| Stage 1 Flash | 0x08000000 | 0x08020000 | 128 KiB | MiniBoot |
| Payload storage | 0x08020000 | 0x08200000 | 1920 KiB | Packaged image |
| SRAM1 | 0x20000000 | 0x2001C000 | 112 KiB | Stage 1 |
| SRAM2 | 0x2001C000 | 0x20020000 | 16 KiB | Stage 1 |
| SRAM3 | 0x20020000 | 0x20030000 | 64 KiB | Stage 1 |
| CCM | 0x10000000 | 0x10010000 | 64 KiB | Unused |
| External SDRAM | 0xD0000000 | 0xD0800000 | 8 MiB | Stage 2 linked region |

Flash boundary 0x08020000 separates the first five erase sectors from payload storage under the normal sector layout. Verify erase configuration before programming payloads. SDRAM assumes non-remapped FMC bank 2; initialization and executable MPU Normal memory attributes verified in Lab 1.2. Do not assume the same mapping for upstream U-Boot/Linux.

## Actual Stage 1 ELF (Lab 1.1.4)
Source baseline: 80893617ac11bae1457f23fe2f181ca03a72af0c. Addresses from developer-provided objdump/nm/readelf output.

| Section | Size (bytes) | VMA | LMA |
| --- | ---: | --- | --- |
| .isr_vector | 428 | 0x08000000 | 0x08000000 |
| .text | 192 | 0x080001AC | 0x080001AC |
| .rodata | 4 | 0x0800026C | 0x0800026C |
| .data | 4 | 0x20000000 | 0x08000270 |
| .bss | 8 | 0x20000004 | No stored bytes (objdump reports 0x08000274) |

| Symbol | Address/value |
| --- | --- |
| __sidata | 0x08000270 |
| __sdata / data_test | 0x20000000 |
| __edata / __sbss / bss_test | 0x20000004 |
| boot_status | 0x20000008 |
| __ebss | 0x2000000C |
| __stack_limit | 0x2002F000 |
| __estack | 0x20030000 |
| __stack_size | 0x1000 |

Flash loadable bytes: 628 (0x274), leaving 130444 bytes in partition. Expected raw BIN size 628 bytes; actual file length not supplied. Static SRAM 12 bytes plus 4096-byte stack budget = 4108 bytes, leaving 192500 bytes. Stack is reserved by symbols/assertion, not an allocated ELF section. No heap. Linker checks current BSS/stack overlap and word alignment; revisit when adding other SRAM sections.

## Stage 2 layout (Lab 1.1.5)
Committed implementation: 15b963225d187b1e84a82727f19da2937dd3cb8f. Values below are developer-supplied ELF/BIN results from the implementation review, not a fresh build of that commit. Final source adds .balign 512; verify rebuilt alignment metadata in 1.1.6.

| Section | Size (bytes) | VMA | LMA |
| --- | ---: | --- | --- |
| .isr_vector | 428 | 0xD0000000 | 0xD0000000 |
| .text | 160 | 0xD00001AC | 0xD00001AC |
| .rodata | 4 | 0xD000024C | 0xD000024C |
| .data | 4 | 0xD0000250 | 0xD0000250 |
| .bss | 8 | 0xD0000254 | No stored bytes (objdump reports 0xD0000254) |

| Symbol | Address/value |
| --- | --- |
| __image_start / vector_table | 0xD0000000 |
| reset_handler (instruction address) | 0xD00001AC |
| ELF entry / Thumb reset vector | 0xD00001AD |
| rodata_test | 0xD000024C |
| __sidata / __sdata / data_test | 0xD0000250 |
| __image_end / __edata / __sbss / bss_test | 0xD0000254 |
| boot_status | 0xD0000258 |
| __ebss | 0xD000025C |
| __stack_limit | 0xD07FF000 |
| __estack | 0xD0800000 |
| __stack_size | 0x1000 |

Measured BIN size 596 bytes (0x254), equal to __image_end - __image_start for this layout. Static SDRAM 604 bytes plus 4096-byte stack budget = 4700 bytes, leaving 8383908 bytes. No heap. Stack budget is not measured high-water usage. BSS and stack excluded from BIN. RX segment contains 592 file/memory bytes, RW segment 4 file bytes and 12 memory bytes. These permissions are ELF metadata, not hardware protection.

Persistent storage provisionally starts at 0x08020000, independent of linked LMA. Do not overlap loader scratch buffers and live payload state. Revisit image end and stack overlap checks if additional allocated sections are introduced. SDRAM initialization and executable mapping verified; independent Stage 2 runtime execution subsequently verified in Lab 1.4.

## Clock driver additions (Lab 1.2.2)

The private clock_rates object contains four uint32_t values (16 bytes); global volatile int clock_status adds a diagnostic object in Stage 1 SRAM. Both are zero-initialized static-duration objects. The historical Lab 1.1.4 ELF sizes/addresses above do not describe the current firmware. Current ELF/MAP sizes and stack high-water usage have not been supplied; inspect them before making new capacity claims. No partition boundaries changed.

## Lab 1.3 packaged storage

Header [0x08020000,0x08020020); payload starts at 0x08020020. Source partition capacity 0x001E0000 (1920 KiB); maximum raw stored payload 0x001DFFE0 = 1,966,048 bytes, before any stricter runtime restrictions. SDRAM capacity 8 MiB does not increase source capacity. Reference 596-byte payload ends at 0x08020274 in Flash and 0xD0000254 in SDRAM. Developer loader now verified: 596-byte Flash and SDRAM dumps are identical, CRC32 0x28397C51. Raw SDRAM maximum is 0x007FF000 (8,384,512 bytes), leaving [0xD07FF000,0xD0800000) for the Stage 2 stack. Source capacity is the tighter limit. Stage 2 BSS remains a linker constraint. Current Stage 1 ELF size/stack high-water unmeasured. See lab03 notes.

## Phase 1 final build (2026-12-22)

Developer clean GNU Arm 13.3.Rel1 build, corresponding to source baseline `e7b9931a8227f1dd02204474fd414aa25d880fe0` (artifact SHA256 not supplied). `size` text category includes read-only sections; stack budgets are not high-water measurements.

| Artifact / category | Stage 1 | Stage 2 |
| --- | ---: | ---: |
| text | 5416 | 1668 |
| data | 24 | 4 |
| bss | 44 | 64 |
| BIN bytes | 5440 | 1672 |
| IMG bytes | — | 1704 |
| RAM budget including 4096-byte stack | 4164 | 5832 |

Stage 1 BIN uses 4.15% of 128 KiB partition. Stage 2 IMG uses 0.087% of 1920 KiB partition. Header payload CRC 0x6409A1D1, header CRC 0x9DF19109, entry 0xD00001AD. Expected stored end 0x080206A8 exclusive. Stage 2 BSS [0xD0000688,0xD00006C8); stack [0xD07FF000,0xD0800000). SVC hardware frame 0xD07FFFC8, pre/post MSP 0xD07FFFE8; 32 bytes, no padding. No partition changes. See [Lab 1.4 evidence](labs/lab04/NOTES.md).

## Native U-Boot observation (Phase 2)

Separate native firmware configuration, not a modification to MiniBoot's partitions. Developer reports Flash base 0x08000000, 2 MiB; SDRAM [0x90000000,0x90800000), 8 MiB; relocation base 0x907CA000, offset 0x887CA000; runtime control FDT 0x905C2CD0. GDB PC 0x907D85BA, SP 0x905C2B68, R9 0x905C7EF0. Initial vector MSP 0x10010000. The SDRAM mapping differs from MiniBoot's 0xD0000000; exact FMC remap mechanism remains to be verified. Raw BIN 169580 bytes; exact copy/BSS/DTB sizes and full reservation layout deferred. See [Phase 2 notes](labs/phase02/NOTES.md).
