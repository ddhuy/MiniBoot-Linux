# Lab 1.3 — Learning and verification notes

## 1.3.1–1.3.4

Quiz 1.3.1 B; storage relocation does not change linked runtime address; branch to load base would interpret vector data as instructions; reject oversized images before reading/copying. Quiz 1.3.2 B; CRC integrity vs semantic correctness, software handoff does not automatically read vectors, fixed-width fields, explicit format compatibility. Header review passed, comments and unsigned magic corrected. CRC theory 1.3.3.1 passed; XOR covered; remaining math accelerated by request. Reused bitwise ISO-HDLC library. Developer confirmed CRC tests/build and corrected packaging tests passed; raw logs not supplied.

Reviewed commit [442c262](https://github.com/ddhuy/MiniBoot-Linux/commit/442c2627f8572f350f5a85bab249b233e832952b): image.h eight uint32_t fields, size and all offsets asserted, little-endian and CRC coverage documented; crc32.c matches reflected ISO-HDLC; test_crc32.c checks 123456789 -> 0xCBF43926 and NULL/0 -> 0. main includes image.h; CRC source added to Makefile (unused code may be GC'd until consumer calls it). mkimage.py rejects empty and <8-byte payload, extracts reset vector, packs <7I then CRC as <I, checks 32-byte header, appends unchanged payload; CLI restricts type to 1. Constants passed by payload Makefile match image.h. Root make image dispatches child image target.

### Review findings

- R01 (medium, fix recommended before integration): child `image:` lacks `$(TARGET).bin` prerequisite, so clean invocation fails or stale binary is packaged after source changes. Minimal fix `image: $(TARGET).bin`; optionally model `.img` as a real target depending on BIN and script. Until fixed run `make payload && make image` sequentially. Do not run parallel independent payload/image targets before fix.
- R02 (low): CLI still accepts unsupported magic/version, arbitrary load address and out-of-range values; struct.pack rejects out-of-range integers but not semantic errors. Normal Makefile arguments valid; validate firmware independently. Optional packer checks source capacity, entry and MSP; prevent input/output path aliasing (including same file). These are improvements, not evidence of failed normal packaging.
- R03 (low): constants duplicated in Makefile and C header; keep synchronized or derive from shared spec later. Host test lacks terminal newline, no integrated test target. No source fixes made by reviewer. Static review only, no fresh independent compilation or script execution of exact commit.

## Reference hardware evidence — not current loader

Earlier combined patch checkpoint 3: boot_status=0x600D600D, all init/memory/MPU/execute/image status zero, execute_result=42, lab_progress=7. loaded_image={type=1,image_size=0x254,load_addr=0xD0000000,entry_addr=0xD00001AD,initial_msp=0xD0800000,crc32=0x28397C51}. Flash header words 3149424D 00000001 00000001 00000254 D0000000 D00001AD 28397C51 EC2F2922. Flash payload and SDRAM vector words D0800000 D00001AD. VTOR=0x08000000, PC=0x0800043C, SP=0x2002FFF4. 596-byte SDRAM dump and original BIN SHA-256 both b61c4303d057d3dd0e9dbeb9f1d8f57b3adc1dfb2fa26109ef8413fa7997f840. No Stage 2 handoff. Reference loader removed for developer to implement independently; no acceptance of current validator/loader inferred from this evidence.

## 1.3.5.1 — Validation architecture (passed 2026-12-06)

Quiz B: bounds before variable-length CRC/copy even if header CRC passes. Bonus 1 reusable buffer-based API; correct storage base 0x08020000. Bonus 2 CRC detects corruption, not semantic correctness/authenticity. Bonus 3 validator read-only with respect to destination, loader copies. Bonus 4 explained: 4 MiB fits SDRAM but exceeds 1920 KiB Flash partition; maximum stored payload 0x001DFFE0 (1,966,048 bytes). Next 1.3.5.2 header validation. No validator implementation reviewed yet.
