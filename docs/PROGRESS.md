# MiniBoot-Linux — Progress

Last updated: 2026-12-25

Current lab: **Lab 3.1 — Why Global Data is needed. Phase 2 coursework complete; examination follow-up deferred by developer's decision to advance.**

Curriculum: [ROADMAP.md](ROADMAP.md). Implementation labs completed: 8 / 32 (including conceptual Phase 2 labs; deferred checks not passed) (excluding Lab 0).

## Lab 0 checklist — completed 2026-11-25

- [x] Create GitHub repository and initial directory structure.
- [x] Review repository structure and AGENTS.md.
- [x] Verify GitHub read access and declared write permission.
- [x] Populate ROADMAP.md with eight phases and 32 labs.
- [x] Prepare initial PROGRESS.md (this file).
- [x] Documentation write test verified; developer reports subsequent local changes committed.
- [x] Local development toolchain works (developer-confirmed; exact versions not recorded).
- [x] ST-LINK and UART connections work (developer-confirmed).
- [x] Use build/ as generated output directory; verified .gitignore on master.
- [x] Verify docs/labs/lab01/ and lab02/ tracked on master.
- Initial architecture and memory layout documented in Lab 1.1.
- [x] Developer confirmed setup prerequisites; Lab 0 complete.

## Learning record

- Prior coursework: Cortex-M4 startup/linker scripts, SDRAM execution, interrupts, Flash bootloader, XMODEM, A/B selection and U-Boot Driver Model.
- Introductory question: answered B correctly. Loading a U-Boot image at an address different from its linked VMA can fail unless its startup and relocation contract supports that address.
- Stage 1 built and hardware-tested by developer; all runtime, vector, VTOR and active BSS clearing checks pass. Source commit 80893617ac11bae1457f23fe2f181ca03a72af0c.

## Lab 1.1 lesson progress

- [x] 1.1.1 Two-stage architecture (quiz B).
- [x] 1.1.2 Memory layout (quiz B and bonus correct).
- [x] 1.1.3 Storage, VMA/LMA (quiz C; pointer relocation follow-up B correct).
- [x] 1.1.4 Stage 1 linker/startup, build, source review and developer hardware verification.
- [x] 1.1.5 Stage 2 linker/startup, source review, ELF and raw BIN verification (developer); PHDRS/MPU quiz C and XN quiz B correct. Source commit 15b963225d187b1e84a82727f19da2937dd3cb8f. Hardware execution deferred.
- [x] 1.1.6 Independent compilation and verification (developer-confirmed completion; raw build/checksum/alignment logs not supplied). Recursive component Makefiles reviewed at b34e92ad73aef6c54a9784971972c0918e3aea78. Payload artifact path regression and clean wildcard corrected in 38c16614fb8745a276beec0414ea4c9b2930a168; developer confirmed final verification; detailed logs not supplied. Developer reports creating tag lab-1.1.5; tag not independently verified.

See [requirements](labs/lab01/README.md) and [evidence](labs/lab01/NOTES.md).

## Lab 1.2 lesson progress

- [x] 1.2.1 System clock architecture.
- [x] 1.2.2 System clock implementation (all seven sublessons; source reviewed at c76d1b9cb6ca05459b4d8f693d5925ba54a3a709; developer GDB registers and runtime checks passed).
- [x] 1.2.3 SDRAM/FMC: accelerated; SRAM vs DRAM quiz passed, remaining theory deferred.
- [x] 1.2.4 SDRAM driver port.
- [x] 1.2.5 Data/address/byte-lane/full 8 MiB and retention tests (reference patch hardware evidence).
- [x] 1.2.6 MPU executable Normal memory.
- [x] 1.2.7 Returning Thumb function in SDRAM (42).
- [x] Simplified Lab 1.2-only integration verified by developer; source 107bb9e2b7eb3053fd02013aeb4090e65e649139. Temporary checkpoint tests removed from normal boot.

See [requirements](labs/lab02/README.md) and [evidence](labs/lab02/NOTES.md).

## Lab 1.3 lesson progress

- [x] 1.3.1 Raw binary versus packaged image (quiz B; storage/load/entry distinction clarified).
- [x] 1.3.2 Image header design (quiz B; source reviewed, CRC coverage and unsigned magic documented).
- [x] 1.3.3 CRC32 library (theory accelerated; developer reports host tests and build passed).
- [x] 1.3.4 Image packaging tool (developer reports tests passed; committed source reviewed at 442c2627f8572f350f5a85bab249b233e832952b). R01 fixed at e913ce440ce981572053a3bc3ec150820e38c578 for the child image target.
- [x] 1.3.5 Image validation: bounded parser, CRC, vector/MSP/entry checks and publish-on-success metadata; positive developer hardware test. Source 4b55190fe727590aa4c28c28f2caf0557f185694, tag lab-1.3.5 verified.
- [x] 1.3.6 Image loader: reusable byte copy, testable loading core, DSB and destination CRC; quizzes .1–.4 B, positive hardware loading verified. Source e913ce440ce981572053a3bc3ec150820e38c578.
- [x] 1.3.7 Integration and verification: coordinator and policy quizzes .1–.2 B; independent 596-byte equality and CRC checks reported passed. Development closure; regression gaps remain. Tags lab-1.3 and lab-1.3.7 verified at loader commit.

See [requirements](labs/lab03/README.md) and [evidence](labs/lab03/NOTES.md). Developer's own loader now has positive hardware evidence, separate from the earlier reference patch. Host test and image dependency findings resolved at 420688a; clean build and host regressions passed. Negative image/loader hardware tests remain unreported; Stage 2 handoff verified in Lab 1.4.

## Lab 1.4 lesson progress

- [x] 1.4.1–1.4.5 Reset vs handoff, mode/privilege, stack selection, masks, pending IRQ cleanup.
- [x] 1.4.6 Direct SDRAM VTOR readback and controlled dispatch verified on target.
- [x] 1.4.7–1.4.8 Assembly trampoline and independent Stage 2 runtime.
- [x] 1.4.9.1–1.4.9.5 Preflight, interrupt preparation (positive path), trampoline, coordinator and Stage 2 execution.
- [x] 1.4.9.6 A BSS poisoning and B SVC functional verification; quiz B correct for each.
- [x] 1.4.9.7 Final review: clean build and host tests at -O0/-O2, B1 invalid MSP rejection. Developer elected to defer B2, B3, B4 and seeded cleanup; Phase 1 final theory quiz answer not recorded. Optional direct SVC single-step not required.

Source baseline `e7b9931a8227f1dd02204474fd414aa25d880fe0`. See [requirements](labs/lab04/README.md) and [evidence](labs/lab04/NOTES.md).

## Phase 2 learning record (2026-12-23–25)

- Lab 2.1: native upstream U-Boot built, flashed and UART prompt observed; GDB PC/SP/R9 in SDRAM verified by developer.
- Lab 2.2: ELF entry, Thumb vectors, VMA/LMA, raw binary spacing, BSS overlay and conceptual relocation completed; exact section sizes and zero BSS reported by size remain uninvestigated.
- Lab 2.3: startup, aligned stack, early GD reservation and initialization studied conceptually; instruction-level GDB trace deferred to Phase 3.
- Lab 2.4: board_init_f/r and intermediate runtime studied conceptually; detailed relocation trace deferred to Phase 4.
- Final open-ended examination: 85/100 (Q1–Q10: 9, 9.5, 8.5, 10, 9, 8, 9, 7.5, 9.5, 5). Numerical threshold met; full Level 1 mastery not signed off. R1 GD reservation vs initialization, R2 transition ordering, R3 interrupt safety not answered. Developer requested advancing; carry these into Phases 3–5.

See [Phase 2 evidence and deferred work](labs/phase02/NOTES.md).

## Phase status

| Phase | Completed | Status |
| --- | --- | --- |
| 1 — Custom bootloader | 4/4 | Functional milestone complete; deferred regression |
| 2 — U-Boot startup | 4/4 | Coursework complete; exam 85/100, follow-up open |
| 3 — Global Data | 0/5 | Next (Lab 3.1) |
| 4 — Relocation | 0/5 | Not started |
| 5 — Integration | 0/4 | Not started |
| 6 — No-MMU Linux | 0/4 | Not started |
| 7 — Direct Linux boot | 0/4 | Not started |
| 8 — Recovery | 0/2 | Not started |

## Environment and dependencies

| Item | Version / status |
| --- | --- |
| Target | STM32F429I-DISC1 |
| Host OS | To be recorded |
| arm-none-eabi-gcc / binutils | GNU Arm toolchain 13.3.Rel1, GCC 13.3.1 per build log; exact binutils version not recorded |
| GDB / OpenOCD | Exact versions not recorded |
| Make / Python | To be recorded |
| U-Boot revision | Local build v2025.04, 34820924edbc4ec7803eb89d9852f4b870fa760a; remote gitlink not yet recorded |
| Linux revision | Not pinned |
| Buildroot revision / Linux toolchain | Not pinned |
| Hardware connectivity | ST-LINK and UART working per developer |

## Open setup notes

- Stage 1 and Stage 2 startup/linker tests and root Makefile implemented. Stage 1 clock, SDRAM and MPU verified on board; developer image validation/loading verified on the positive path; handoff and Stage 2 runtime verified, including SVC.
- third_party directories contain placeholders; actual submodules will be added at the relevant labs.
- docs/labs/lab01/ and lab02/ are tracked; add notes as labs proceed.
- build/ is the agreed output directory and is ignored by Git.
- Custom second-stage U-Boot support, SDRAM mapping, XIP placement and available Flash capacity require verification.
- Shared mk/toolchain.mk uses conditional TOOLCHAIN_PATH and CROSS_COMPILE defaults; local absolute default remains, but environment/command-line overrides are supported.

## Next lab

Lab 3.1 — Why Global Data is needed. Read [requirements](labs/lab09/README.md). Revisit GD reservation and runtime transition ordering during Phase 3; revisit interrupt safety during Phase 4 and before Phase 5 integration. Use open-ended quizzes only. Carry Phase 1 regression items forward.

## Record format for subsequent labs

For each lab record: date, status, learning objectives, implementation changes, build commands/results, hardware/GDB evidence, quiz outcome, unresolved issues and commit/tag. Do not mark a hardware milestone complete without evidence. Consolidate each documentation update into one documentation-only Git commit.
