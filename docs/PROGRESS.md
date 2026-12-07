# MiniBoot-Linux — Progress

Last updated: 2026-12-06

Current lab: **Lab 1.3 — lessons 1.3.1–1.3.4 complete (packaging build dependency follow-up open); 1.3.5.1 theory passed; next 1.3.5.2**

Curriculum: [ROADMAP.md](ROADMAP.md). Implementation labs completed: 2 / 32 (excluding Lab 0).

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
- [x] 1.3.4 Image packaging tool (developer reports tests passed; committed source reviewed at 442c2627f8572f350f5a85bab249b233e832952b). Open R01: image target lacks BIN prerequisite.
- [ ] 1.3.5 Image validation: 1.3.5.1 quiz B passed; next 1.3.5.2 header validation.
- [ ] 1.3.6 Image loader.
- [ ] 1.3.7 Integration and verification.

See [requirements](labs/lab03/README.md) and [evidence](labs/lab03/NOTES.md). Previous combined reference patch passed positive hardware loading tests but is not the developer's current loader implementation.

## Phase status

| Phase | Completed | Status |
| --- | --- | --- |
| 1 — Custom bootloader | 2/4 | In progress (Lab 1.3, 4/7 lessons complete) |
| 2 — U-Boot startup | 0/4 | Not started |
| 3 — Global Data | 0/5 | Not started |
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
| U-Boot revision | Not pinned |
| Linux revision | Not pinned |
| Buildroot revision / Linux toolchain | Not pinned |
| Hardware connectivity | ST-LINK and UART working per developer |

## Open setup notes

- Stage 1 and Stage 2 startup/linker tests and root Makefile implemented. Stage 1 clock, SDRAM and MPU verified on board; developer image validation/loading and handoff remain pending. Stage 2 runtime not yet executed.
- third_party directories contain placeholders; actual submodules will be added at the relevant labs.
- docs/labs/lab01/ and lab02/ are tracked; add notes as labs proceed.
- build/ is the agreed output directory and is ignored by Git.
- Custom second-stage U-Boot support, SDRAM mapping, XIP placement and available Flash capacity require verification.
- Shared mk/toolchain.mk uses conditional TOOLCHAIN_PATH and CROSS_COMPILE defaults; local absolute default remains, but environment/command-line overrides are supported.

## Next lab

Lesson 1.3.5.2 — Header validation. Address packaging dependency R01; introduce bounded buffer-based validation and error codes. Continue original mentoring approach; no full implementation unless explicitly requested.

## Record format for subsequent labs

For each lab record: date, status, learning objectives, implementation changes, build commands/results, hardware/GDB evidence, quiz outcome, unresolved issues and commit/tag. Do not mark a hardware milestone complete without evidence. Consolidate each documentation update into one documentation-only Git commit.
