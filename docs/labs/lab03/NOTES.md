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


## Lab 1.3 closure — 2026-12-13

Reviewed committed validator [4b55190](https://github.com/ddhuy/MiniBoot-Linux/commit/4b55190fe727590aa4c28c28f2caf0557f185694) via current source and loader [e913ce4](https://github.com/ddhuy/MiniBoot-Linux/commit/e913ce440ce981572053a3bc3ec150820e38c578). Verified tags lab-1.3.5 -> 4b55190fe727590aa4c28c28f2caf0557f185694; lab-1.3 and lab-1.3.7 -> e913ce440ce981572053a3bc3ec150820e38c578. All source tags unchanged.

Validator uses bounded local header copy, magic/version/header CRC/type/size/source and destination checks, payload CRC, minimum vector size, exact MSP, Thumb and entry agreement/range checks, then publishes image_info. Loader consumes validated metadata, checks arguments, fixed destination, size and overlap, copies payload with mb_memcpy, executes mb_dsb and verifies destination CRC. Internal loading core now has external linkage, a size_t capacity and NULL checks. barrier.h uses ARMv7E-M DSB with memory clobber and explicit MB_HOST_TEST compiler-only fallback. main.c checks each result, retains error domains and parks without handoff. Previous loader R01–R03 and R05 resolved; duplicate size check retained intentionally. Packaging R01 resolved for child image target. Vector alignment compile-time assertions present.

### Developer's own hardware evidence (not reference patch)

Validation-only run: image_status=0, type=1, source=0x08020020, size=596, load=0xD0000000, entry=0xD00001AD, initial_msp=0xD0800000, payload CRC=0x0614FF2B, header CRC=0xF7229B23. Later loader run used a different valid payload CRC=0x28397C51, header CRC=0xEC2F2922. loader_status=0; first eight payload words match source and SDRAM. PC=0x08000620 (park+4), MSP=0x2002FFF4, VTOR=0x08000000, CONTROL=0. No Stage 2 execution.

Independent developer Python check: both dump sizes 596, byte equality assertion passed, both zlib CRC32 values 0x28397C51, SHA256 b61c4303d057d3dd0e9dbeb9f1d8f57b3adc1dfb2fa26109ef8413fa7997f840; PASS: Complete payload verification. Positive hardware acceptance complete. Exact firmware build hash was not captured on target; evidence is developer-reported, not a new reviewer-run test.

### Final committed-source review and follow-ups

- Medium: tests/test_image.c still calls the old two-argument image_validate API; current header requires three arguments. Its valid and unaligned positive cases also contain only a 32-byte header declaring a 596-byte payload, so updating arguments alone is insufficient. Replace with complete fixtures and check metadata publication/failure preservation. No tracked test_mem.c or test_loader.c in reviewed tree. Full local host regression remains open.
- Medium: payload flash target depends on $(TARGET).img but no rule produces that file by name (only phony image target). Clean make flash_pl can fail and existing IMG may be stale. Model IMG as actual target depending on BIN and mkimage.py; image and flash depend on IMG. Root all currently launches separate recursive payload and image builds, which can race under make -j; serialize or share dependencies. Mark flash_pl and component flash targets phony (low).
- Low: document internal image_load_into preconditions (readable stable source, actual destination capacity, metadata disjoint from destination); current public wrapper contract covers normal use. No requirement to duplicate all validator checks.
- Negative hardware tests remain open: invalid source -> image_status=-11, loader_status=-100; injected SDRAM corruption before CRC -> image_status=0, loader_status=-5; restore valid image and verify. Complete host sanitizer suite and fresh full firmware build not independently verified in this review. No production source changes made.

Lab 1.3 development and positive hardware milestone closed; not a claim of complete regression qualification. Next Lab 1.4.1. Confirm VTOR at 0xD0000000 and controlled exception dispatch before depending on external vector ownership.

## Phase 1 regression follow-up — 2026-12-22

Historical findings above retained. Commit `420688a6ea88e47e5160831b778bf87a88976804` resolves obsolete validator test API, adds memory/loader tests and corrects image dependencies (current lab-1.3 tag points to this fix). Developer clean `make -j4 all` and `make test HOST_CC=gcc` passed at -O0 and -O2: CRC32 0xCBF43926, 9616 copy cases, 39 validator cases, 27 loader cases per optimization level including integration. No new independent sanitizer run or negative image/loader hardware test evidenced. Lab 1.4 handoff and SVC positive tests passed; deferred items tracked in [Lab 1.4 notes](../lab04/NOTES.md). Optional packer hardening and internal API documentation remain follow-ups.
