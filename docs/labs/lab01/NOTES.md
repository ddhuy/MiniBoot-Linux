# Lab 1.1 — Learning and verification notes

## Theory and quizzes
- 1.1.1: B, correct. Each ELF independently resolves linker symbols such as __sbss.
- 1.1.2: B, correct. Initial stack/data/BSS cannot depend on SDRAM before initialization. Uninitialized accesses may fault or behave unreliably; locals can also reside in registers.
- Bonus: Stage 2 linker need not know Flash storage address when the raw image is copied to its linked SDRAM base.
- 1.1.3: C, correct. The loader places initialized data; Stage 2 clears BSS.
- Pointer bonus initially confused absolute pointers with relative offsets. Follow-up B, correct: add 0x00200000 to stored 0xD0000700 to obtain 0xD0200700 when relocating image by 2 MiB. Do not adjust integers or all words blindly. Loading at linked VMA is not self-relocation.

## Lab 1.1.4 implementation
Source commit: [8089361](https://github.com/ddhuy/MiniBoot-Linux/commit/80893617ac11bae1457f23fe2f181ca03a72af0c).
Reviewed committed Makefile, startup.S and linker.ld; results below supplied by developer from local build and physical board, not independently reproduced by reviewer.

### Review findings
| ID | Finding | Resolution |
| --- | --- | --- |
| R01 | Portable toolchain default | Deferred; CROSS_COMPILE can be overridden on make command line; default path remains local |
| R02 | Explicit soft-float ABI | Fixed |
| R03 | Explicit VTOR + barriers | Fixed |
| R04 | Linker word alignment assertions | Fixed |
| R05 | Separate .text/.rodata | Fixed |
| R06 | Post-indexed copy | Fixed |

No blocking findings. Future robustness: revisit stack overlap checks when adding SRAM sections; actual vector table address is aligned although ELF section reports alignment 2**0.

### ELF inspection
```
Section       Size       VMA       LMA
.isr_vector   000001ac   08000000  08000000
.text         000000c0   080001ac  080001ac
.rodata       00000004   0800026c  0800026c
.data         00000004   20000000  08000270
.bss          00000008   20000004  08000274 (no stored contents)

Entry point 0x080001ad
Type Offset   VirtAddr   PhysAddr   FileSiz MemSiz  Flg Align
LOAD 0x001000 0x08000000 0x08000000 0x00270 0x00270 R E 0x1000
LOAD 0x002000 0x20000000 0x08000270 0x00004 0x0000c RW  0x1000

text data bss dec hex
624  4    8   636 27c

08000000 R vector_table
080001ac T reset_handler
0800020c T main
0800026c R rodata_test
08000270 A __sidata
20000000 D data_test / __sdata
20000004 B bss_test / __sbss
20000004 D __edata
20000008 B boot_status
2000000c B __ebss
2002f000 A __stack_limit
20030000 R __estack
```
Flash payload 628 bytes expected; SRAM static 12 bytes; stack budget 4096 bytes. Second LOAD has 4 file bytes and 12 memory bytes; extra 8 bytes correspond to BSS. ELF entry low bit indicates Thumb, not an odd instruction address.

### GDB evidence (developer)
```
(gdb) p/x data_test
$1 = 0x12345678
(gdb) p/x bss_test
$2 = 0x0
(gdb) p/x rodata_test
$3 = 0xabcdef12
(gdb) p/x boot_status
$4 = 0x600d600d
(gdb) x/2wx 0x08000000
0x8000000: 0x20030000 0x080001ad
(gdb) x/wx 0xE000ED08
0xe000ed08: 0x08000000
(gdb) monitor reset halt
Unable to match requested speed 2000 kHz, using 1800 kHz
Unable to match requested speed 2000 kHz, using 1800 kHz
[stm32f4x.cpu] halted due to debug-request, current mode: Thread
xPSR: 0x01000000 pc: 0x080001ac msp: 0x20030000
(gdb) set variable bss_test = 0xDEADBEEF
(gdb) b main
Breakpoint 1 at 0x8000210: file bootloader/common/main.c, line 19.
Note: automatically using hardware breakpoints for read-only addresses.
(gdb) c
Continuing.
Breakpoint 1, main () at bootloader/common/main.c:19
19      if (data_test != 0x12345678U)
(gdb) p/x bss_test
$5 = 0x0
```
All tests pass. Active BSS clear demonstrated by deliberately poisoning the variable before startup and observing zero at main. Adapter clock fallback 1800 kHz is nonblocking. Reset PC is even; vector entry contains Thumb bit; xPSR T bit is set.

## Outcome
Lesson 1.1.4 passed. Stage 1 C runtime verified on developer's board. Lab 1.1 as a whole is still in progress; Stage 2 and independent build verification remain. Next: Lesson 1.1.5. No SDRAM or integrated handoff tests yet.

## Lab 1.1.5 — Stage 2 implementation (2026-11-30)

Source commit: [15b9632](https://github.com/ddhuy/MiniBoot-Linux/commit/15b963225d187b1e84a82727f19da2937dd3cb8f).
Committed linker.ld, startup.S, main.c and root Makefile reviewed. Developer build evidence below predates final source alignment change; clean rebuild of committed revision pending in 1.1.6.

### Build issue and resolution
GNU Arm GCC 13.3.1 link initially failed: "has a LOAD segment with RWX permissions"; --fatal-warnings promoted the warning to an error. All sections share SDRAM; automatic segment generation combined writable and executable sections. Fixed by explicit PHDRS code PT_LOAD FLAGS(5) and data PT_LOAD FLAGS(6), assigning vectors/text/rodata to code and data/BSS to data. Fatal warnings retained. ELF flags describe loader intent, not MPU configuration. Raw BIN does not retain program headers.
Quiz: ELF permissions vs hardware MPU, C correct. XN instruction fetch, B correct. MPU can reject execution despite successful copying/readback and RX ELF metadata; IACCVIOL may escalate to HardFault. No MPU implementation yet.

### Developer ELF inspection
```
Section       Size       VMA       LMA
.isr_vector   000001ac   d0000000  d0000000
.text         000000a0   d00001ac  d00001ac
.rodata       00000004   d000024c  d000024c
.data         00000004   d0000250  d0000250
.bss          00000008   d0000254  d0000254 (no stored bytes)

Entry point 0xd00001ad
Type Offset   VirtAddr   PhysAddr   FileSiz MemSiz  Flg Align
LOAD 0x001000 0xd0000000 0xd0000000 0x00250 0x00250 R E 0x1000
LOAD 0x001250 0xd0000250 0xd0000250 0x00004 0x0000c RW  0x1000

text data bss dec hex
592  4    8   604 25c

d0000000 R __image_start / vector_table
d00001ac T reset_handler
d00001ec T main
d000024c R rodata_test
d0000250 D data_test / __sdata
d0000250 A __sidata
d0000254 D __edata / __image_end
d0000254 B __sbss / bss_test
d0000258 B boot_status
d000025c B __ebss
d07ff000 A __stack_limit
d0800000 R __estack
```
Both initialized segments have equal VMA/LMA. Second segment has 4 file bytes and 12 runtime bytes. Segment p_offset and p_vaddr are congruent modulo 0x1000, despite second segment not starting on a page boundary; this is valid ELF, not a guarantee of page-level W^X.

### Developer raw binary verification
```
# wc -c build/payloads/baremetal/payload.bin
596 build/payloads/baremetal/payload.bin
# od -An -tx4 -N8 build/payloads/baremetal/payload.bin
 d0800000 d00001ad
# od -An -tx4 -j 0x24c -N8 build/payloads/baremetal/payload.bin
 cafebabe 87654321
```
All checks pass. 596 bytes equals image_end minus image_start; BSS clear is 8 bytes; 4 KiB stack excluded. Expected boot_status 0x600D0002 has not been observed on hardware.

### Final committed source review
- PHDRS, image bounds, LMA/VMA equality, vector and BSS alignment and stack overlap assertions present.
- Startup preserves initialized data, sets MSP/VTOR with barriers, clears BSS, calls main, parks on return. Entry assumes privileged Thread mode using MSP.
- Corrected vector comment and added .balign 512; earlier inspection reported 2**0, so verify final alignment metadata (expected 2**9) after rebuild.
- Root Makefile: make bootloader, make payloads (plural), make all; independent object lists/linker scripts/MAP files, target-specific include directories and dependency tracking.
- Nonblocking: local toolchain default, future allocated/orphan sections may require updated image-end and stack checks, MAP files are link side effects (missing MAP alone does not trigger relink).
- No source edits made by reviewer. No independent compile, flash or hardware execution performed.

### Outcome
Lesson 1.1.5 passed at artifact level. Lesson 1.1.6 remains: clean-build each target separately and together, confirm independent artifacts and compare BINs, inspect final vector alignment and record results. Lab 1.1 not yet closed. SDRAM/MPU and handoff remain later labs.

## Lab 1.1.6 — Recursive build refactoring review (2026-11-30)

Source commit: [b34e92a](https://github.com/ddhuy/MiniBoot-Linux/commit/b34e92ad73aef6c54a9784971972c0918e3aea78). Reviewed all four changed Makefiles. No firmware source changes in this commit. Developer reports creating lab-1.1.5 tag; not independently verified.

Root Makefile dispatches via $(MAKE) -C, exports absolute ROOT_DIR/BUILD_DIR and ARCH/SOC/BOARD, defaults PAYLOAD to baremetal, exposes make payload (singular) and retains make flash_bl. Children use local source/linker paths, independent object/dependency lists, separate flags and linker rules, and shared mk/toolchain.mk. No mk/common.mk introduced; shared rules can be considered later. Conditional toolchain defaults improve configurability but retain local absolute default.

### Review findings
| ID | Severity | Finding / recommendation |
| --- | --- | --- |
| R01 | Required for agreed interface | Payload TARGET is $(BUILD_DIR)/payloads/baremetal, so ELF/BIN/MAP are siblings of object directory instead of contained in it. Restore $(BUILD_DIR)/payloads/baremetal/payload. |
| R02 | Recommended | Payload clean uses rm -f -- "$(TARGET)"*; can match unrelated sibling files. After R01, remove wildcard and delete only component output directory. |
| R03 | Low | Both component INCLUDES use -I ./ after changing working directory; old root include path is no longer present. Current test sources do not require project-root headers, but use explicit -I $(ROOT_DIR) if that include contract is needed. |
| R04 | Low | Changes to Makefiles, flags or toolchain variables do not automatically invalidate all objects; use clean rebuilds for configuration changes. MAP is a link side effect, not independent tracked target. |
| R05 | Defensive | Clean paths use quoted arguments, but BUILD_DIR is overridable; ensure intended generated directory before cleaning. PAYLOAD should select only known implemented components. |

Recursive Make processes have separate local variable namespaces; exported variables and command-line overrides can still propagate. A single root make -W test is no longer sufficient for child-local dependencies. Use child-local -n -W tests and inspect root dispatch/build output separately. Repeated root make all can print recursive dispatch even if no compiler/linker runs.

Final status: source review complete with R01 open; no independent compile or hardware execution performed. Need final developer build logs/checksums (including baseline comparison if available), component clean isolation, incremental and parallel results, and final vector alignment evidence. Lab 1.1.6 remains open. Documentation updated without editing firmware or Makefiles.

### R01/R02 correction (2026-11-30)
Source fix: [38c1661](https://github.com/ddhuy/MiniBoot-Linux/commit/38c16614fb8745a276beec0414ea4c9b2930a168).
At developer request, changed only payloads/baremetal/Makefile: TARGET now equals $(BUILD_DIR)/payloads/baremetal/payload, and the clean rule removes only $(BUILD_DIR)/payloads/baremetal rather than also deleting a wildcard of sibling files. R01 and R02 are resolved in source; actual build and clean isolation tests remain pending. A project-wide clean is recommended once when migrating to remove stale old-layout artifacts (check BUILD_DIR first). No firmware instructions, linker scripts or compiler flags changed. Earlier review findings above are historical. Remaining low-priority findings are unchanged. Final developer build, checksum and ELF evidence still required before closing Lab 1.1.6. No independent compilation, deletion of local artifacts or hardware execution performed.

## Lab 1.1.6 closure (recorded 2026-12-03)

Developer subsequently confirmed final independent build verification passed. Lab 1.1 is complete at build/artifact level; raw final build/checksum/ELF alignment logs were not supplied, so no new exact sizes or hashes are claimed. Earlier pending-status entries are historical. Stage 2 hardware execution remains deferred to later labs.
