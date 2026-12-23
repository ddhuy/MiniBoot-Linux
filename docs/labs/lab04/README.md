# Lab 1.4 — Safe CPU handoff

Status: functionally complete, 2026-12-22; next Lab 2.1. Developer elected to defer remaining regression tests. See [evidence](NOTES.md) and [lab03 notes](../lab03/NOTES.md).

Goal: safely transfer execution from Stage 1 Flash/SRAM to Stage 2 SDRAM while preserving required clock/FMC/MPU configuration. Hardware reset is not equivalent to a software branch.

| Lesson | Topic |
| --- | --- |
| 1.4.1 | Hardware reset versus software handoff |
| 1.4.2 | Thread/Handler mode and privilege |
| 1.4.3 | MSP, PSP and CONTROL |
| 1.4.4 | PRIMASK, BASEPRI and FAULTMASK |
| 1.4.5 | SysTick, NVIC and pending interrupts |
| 1.4.6 | VTOR relocation and exception ownership |
| 1.4.7 | Assembly handoff trampoline |
| 1.4.8 | Stage 2 startup and C runtime |
| 1.4.9 | Implementation and hardware verification |

Acceptance: only hand off after validation and loading succeed; define inherited hardware and interrupt policy; establish privileged Thread/MSP contract; no old-stack access after switching MSP; verify actual VTOR readback and controlled exception dispatch (external SDRAM support established on target); observe Stage 2 entry PC and MSP, BSS initialization, preserved data and expected boot_status 0x600D0002; no return to Stage 1. Functional acceptance met; see actual GDB evidence and explicitly deferred cases in [NOTES.md](NOTES.md).

### Implementation and closure

1.4.9.1 preflight; .2 interrupt preparation; .3 assembly trampoline; .4 coordinator; .5 first Stage 2 execution; .6 A BSS poisoning and B SVC; .7 final review. Positive path and B1 rejection verified. Clean build and host regression passed. B2 invalid Thumb entry, B3 vector mismatch, B4 final positive control and C seeded IRQ cleanup deferred. Optional direct exception-frame single-step not performed. No claim of exhaustive qualification.
