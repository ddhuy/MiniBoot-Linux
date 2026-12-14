# MiniBoot-Linux — Boot protocol

## Verified Stage 1 reset contract (Lab 1.1.4)
Normal internal Flash boot. Vector table at 0x08000000, 107 words (428 bytes), address aligned to 512 bytes. First word 0x20030000; second word 0x080001AD (Thumb entry). Actual reset instruction address 0x080001AC. Hardware reset uses vector entries, not ELF e_entry.
Startup sets MSP, writes SCB VTOR (0xE000ED08) to 0x08000000 and executes DSB/ISB. Copies aligned .data words from __sidata to [__sdata,__edata), zeros [__sbss,__ebss), calls main(), loops if main returns. Core exception handlers are weak aliases; external vectors use default handler except reserved IRQ 79. Soft-float ABI, no FPU initialization. Developer GDB tests verified vectors, VTOR, reset PC/MSP and active BSS clearing.

## Bare-metal Stage 2 contract (startup and loader implemented; handoff pending)
- Raw binary linked for SDRAM at 0xD0000000; packaged image storage 0x08020000, raw payload starts 0x08020020.
- Stage 1 initializes SDRAM and executable Normal MPU mapping before loading. Validator checks source and raw destination bounds, then payload CRC and bare-metal vector contract. Runtime BSS bounds remain a linker responsibility.
- Validator requires 107 vector words (428 bytes), 512-byte aligned destination, initial MSP exactly 0xD0800000, matching odd reset vector/header entry, and at least two entry bytes within the payload beyond vectors. Loader copies only raw payload, checks source/destination overlap, executes DSB and compares destination CRC32. Metadata must remain stable and outside destination.
- Handoff must be from privileged Thread mode with appropriate MSP/CONTROL state, not an exception handler. Quiesce relevant interrupts, SysTick, pending NVIC state, DMA and peripherals; define which hardware state is inherited. Set VTOR and use required barriers; change MSP and branch without subsequent old-stack accesses (assembly trampoline).
- Stage 2 inherits initialized clocks/FMC/MPU as agreed. It must not clear initialized image bytes or disable the memory configuration supporting its own execution. It zeros its own BSS; no second .data copy when loaded at VMA=LMA. Interrupt mask policy and re-enabling are to be finalized before handoff.
- Entry is non-returning; failure stays in Stage 1 recovery path. Image header, CRC, packer, validator and loader implemented and positively verified in Lab 1.3; handoff in 1.4. External SDRAM VTOR support and actual exception dispatch remain unverified.

## Stage 2 artifact evidence (Lab 1.1.5)
Developer inspected 596-byte raw BIN, first words 0xD0800000 and 0xD00001AD, and offsets 0x24C/0x250 containing 0xCAFEBABE and 0x87654321 respectively. Committed startup sets SP and VTOR, executes DSB/ISB, clears BSS only, calls main, and loops if main returns. Expected boot_status 0x600D0002 is not yet measured. The final source includes explicit 512-byte vector alignment; clean rebuild verification pending.

PHDRS code FLAGS(5) and data FLAGS(6) remove the ELF RWX segment warning while retaining fatal warnings. Raw BIN has no program headers; neither MEMORY attributes nor ELF flags configure MPU. Loader must enable suitable executable Normal SDRAM memory before branching or transferring VTOR ownership. An XN instruction fetch raises an instruction access violation, potentially escalating to HardFault; if fault handlers also reside in inaccessible memory, lockup is possible. Handoff must not rely on payload code to enable its own initially prohibited instruction fetches.

## Future U-Boot and Linux contracts
Separate protocols will be derived from pinned upstream startup code and image formats. Do not assume vector-table entry or identical SDRAM mapping. Loading at linked address differs from relocation; relocation records identify selective fixups. CRC32 detects corruption, not authenticity.

## Stage 1 clock contract (Lab 1.2.2)

After C runtime initialization, main calls clock_init once. On error, main parks for debugging; on success, nominal 168 MHz SYSCLK/HCLK, 42 MHz PCLK1 and 84 MHz PCLK2 are published. HSI and main PLL remain enabled, Scale 1 ready, Flash latency 5 WS and ART features enabled. No actual Stage 2 handoff yet; inherited clock state must be documented and checked when implementing it. Physical frequency and failure paths remain unmeasured/untested.

## MiniBoot Image V1 contract (Lab 1.3.2–1.3.4)

32-byte header, eight little-endian uint32_t fields at offsets 0,4,8,12,16,20,24,28: magic=0x3149424D (MBI1), version=1, type (1 bare-metal; 2 U-Boot and 3 Linux reserved), image_size, load_addr, entry_addr, crc32, header_crc32. Payload begins at offset 32. image_size excludes header, BSS and stack. CRC-32/ISO-HDLC (reflected polynomial 0xEDB88320, init/final XOR 0xFFFFFFFF) over exactly payload bytes and separately first 28 header bytes. CRC is not authentication or semantic correctness. Bare-metal packer extracts reset vector from offset 4; validator independently checks agreement, Thumb bit, entry range and initial MSP. Trusted linker contract supplies runtime BSS/stack reservations not represented in V1 header. Validator takes source buffer, trusted available byte count and output image_info pointer; checks header availability before reading, bounds before payload CRC, no destination writes. Output is unchanged on failure; check status before consumption. Source pointer is borrowed until loading finishes. Loader returns pre-copy errors without writes; CRC failure can leave modified bytes. Coordinator retains separate image_status and loader_status, initially -100; never advances on failure. Positive hardware state: PC 0x08000620, MSP 0x2002FFF4, VTOR 0x08000000, CONTROL 0. See lab03 notes.
