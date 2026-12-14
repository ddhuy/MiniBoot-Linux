# Lab 1.4 — Safe CPU handoff

Status: planned; next 1.4.1. Lab 1.3 positive loading verified, regression items remain in [lab03 notes](../lab03/NOTES.md).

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

Acceptance: only hand off after validation and loading succeed; define inherited hardware and interrupt policy; establish privileged Thread/MSP contract; no old-stack access after switching MSP; verify actual VTOR readback and controlled exception dispatch (external SDRAM support not yet established); observe Stage 2 entry PC and MSP, BSS initialization, preserved data and expected boot_status 0x600D0002; no return to Stage 1. Record failures and actual GDB evidence. No implementation yet.
