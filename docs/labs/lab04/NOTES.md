# Lab 1.4 — Learning and verification notes

Closure: 2026-12-22. Functional development milestone complete; developer requested deferral of remaining regression tests before native U-Boot study. Hardware evidence below is developer-provided GDB/build output, not a new reviewer-run hardware test.

## Source history

- 190b480: boot check baremetal.
- de5635a: boot prepare interrupts.
- b65659c: arch handoff.
- fc519fa: boot baremetal (coordinator, literal-pool LR guard, temporary linker retention removed).
- e7b9931a8227f1dd02204474fd414aa25d880fe0: final SVC test and Stage 1 comment cleanup. Source reviewed remotely; redundant conditional before park remains harmless. No source change during documentation closure.

## 1.4.1–1.4.8 concepts

Reset vs branch, Thread/Handler and privilege, MSP/PSP/CONTROL, PRIMASK/BASEPRI/FAULTMASK, SysTick and NVIC pending/active state, VTOR, AAPCS assembly handoff and independent runtime. Direct VTOR write/readback at 0xD0000000 verified on STM32F429 (CPUID 0x410FC241); controlled earlier vector fetch from SDRAM used Flash handler/SRAM stack, not yet full SDRAM dispatch. No general Cortex-M VTOR support claim. Stage 2 linked VMA=LMA; loader copies initialized bytes and startup clears BSS only.

## 1.4.9.1–1.4.9.5 implementation and first execution

Preflight checks metadata/context and actual loaded vector agreement. Interrupt prep masks configurable exceptions, stops SysTick, clears three NVIC banks (reserved IRQ79 excluded), clears SysTick/PendSV pending and verifies state; peripheral/DMA quiescence assumed by current reset path. Positive path reached trampoline. NMI/HardFault remain possible; VTOR switch and MSP switch are not atomic.

At trampoline entry PC=0x0800020C, R0=0xD0800000, R1=0xD00001AD, R2=0xD0000000, MSP=0x2002FFE0, CONTROL=0, VTOR=0x08000000; image_status=loader_status=0, handoff_status=-100. Before BX at 0x0800023E, MSP=0xD0800000, VTOR=0xD0000000, LR=0x08000241 (guard at 0x08000240). After BX PC=0xD00001AC, masks 1/0/0 and CONTROL=0. Stage 2 main PC=0xD000022C, MSP=0xD07FFFFC, data_test=0x87654321, rodata_test=0xCAFEBABE, bss_test=0, boot_status=0x600D0002. Return guard address verified, not deliberately exercised. Old addresses apply to that build only.

Debugging: symbolic hardware breakpoint produced even/odd locations and stale OpenOCD breakpoint; use raw even instruction address and check both GDB and monitor bp lists. Hardware breakpoint insertion in SDRAM failed; exact cause not independently established.

## 1.4.9.6 A — BSS poisoning

Original 596-byte payload: BSS [0xD0000254,0xD000025C). At trampoline after loader verification, words at 0xD000024C were CAFEBABE 87654321 00000000 600D0002. Injected DEADBEEF at 0xD0000254 and A5A5A5A5 at 0xD0000258, confirmed both. Continued to main; words CAFEBABE 87654321 00000000 600D0002. Functional pass; individual clearing stores and transient boot_status zero not directly observed. SDRAM retention through monitor reset halt is possible, not guaranteed. Quiz B correct: prove startup does not rely on already-zero RAM.

## 1.4.9.6 B — Entire SDRAM exception path

Strong svc_handler captures MSP and EXC_RETURN, tail-branches to C; svc_trigger records pre/post MSP, unmasks only during controlled SVC, resumes with CPSID I. GCC disassembly: handler 0xD00001EA, C handler 0xD0000294, SVC 0xD0000202, resume 0xD0000204; handler C prologue uses 16 bytes, saves LR before BL read_ipsr; POP {r7,pc} at 0xD000031C triggers exception return. Preflight checks masks, vector, pending state, SysTick and CCR.STKALIGN.

| Diagnostic | Measured |
| --- | --- |
| PC in main | 0xD000065A |
| boot_status / svc_test_status | 0x600D0002 / 0 |
| SVC vector at 0xD000002C | 0xD00001EB |
| svc_count / svc_frame_valid | 1 / 1 |
| svc_ipsr / svc_vtor | 11 / 0xD0000000 |
| svc_frame_addr | 0xD07FFFC8 |
| svc_exc_return | 0xFFFFFFF9 |
| svc_stacked_pc | 0xD0000204 |
| svc_stacked_lr | 0xD0000483 |
| svc_stacked_xpsr | 0x61000000 |
| svc_msp_before / after | 0xD07FFFE8 / 0xD07FFFE8 |
| svc_ipsr_after / svc_primask_after | 0 / 1 |
| Frame size / padding flag | 32 / 0 |
| Final PRIMASK / BASEPRI / FAULTMASK | 1 / 0 / 0 |

Functional acceptance passed. Basic hardware frame, Handler mode, SDRAM vector and code, restored MSP and Thread mode demonstrated by recorded diagnostics. Active raw-frame single-step optional and not performed. Quiz B correct: EXC_RETURN interpreted in Handler mode rather than ordinary instruction fetch. PRIMASK restored explicitly by resume code, not hardware unstacking.

## 1.4.9.7 — Final regression and closure

A passed: make clean; make -j4 all; make test HOST_CC=gcc. GNU Arm 13.3.Rel1; no warnings shown. Host -O0/-O2 each CRC32=0xCBF43926, memory copy 9616 cases, validator 39, loader 27 including integration. Stage 1 text/data/bss=5416/24/44, BIN=5440; Stage 2=1668/4/64, BIN=1672, IMG=1704. Header magic 0x3149424D, version/type=1, load 0xD0000000, entry 0xD00001AD, payload CRC 0x6409A1D1, header CRC 0x9DF19109. Artifact SHA256 not supplied; exact flashed binary hashes not independently established.

B1 passed: break at boot_check_baremetal 0x08000B18 after validation/loading, both statuses=0, handoff_status=-100, MSP=0x2002FFE0, CONTROL=0, VTOR=0x08000000. Inject metadata initial_msp=0xD0700000; actual loaded vectors unchanged D0800000 D00001AD. Continued to park PC=0x0800065E, MSP=0x2002FFF4, CONTROL=0, VTOR=0x08000000, handoff_status=-5, image_status=loader_status=0. GDB displayed suspicious info parameter at first instruction; incoming R0 vs &validated_image not directly compared; rejection behavior correct. Reset restores metadata on next normal boot; post-B1 sanity run not reported.

| Remaining test | Status / expected result |
| --- | --- |
| B2 even metadata entry | Deferred; -6, remain Stage 1 |
| B3 loaded vector mismatch | Deferred; -9, remain Stage 1 |
| B4 final positive control after negative tests | Deferred; normal Stage 2 success (earlier positive tests passed) |
| C seeded SysTick/NVIC/PendSV cleanup | Deferred; mask before seeding, verify disabled/cleared state |
| Lab 1.3 negative image/loader hardware tests | Not reported; see lab03 notes |
| Direct SVC single-step | Optional, not performed |

Resolve deferred regressions preferably before Phase 5 integration. Stack high-water, fault/NMI behavior, real peripheral/DMA shutdown, production recovery and authentication not qualified. CRC32 is integrity only. Phase 1 final theory quiz answer not recorded. Next Lab 2.1 native U-Boot, pinned upstream revision and board configuration; no upstream revision pinned yet.
