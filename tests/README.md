# Host regression tests

Run from the repository root on a little-endian Linux host with GCC or Clang:

```sh
make test HOST_CC=gcc
```

The host compiler is independent of the Cortex-M4 cross compiler. The suite
compiles and runs the four test programs at `-O0` and `-O2` with strict warnings,
AddressSanitizer and UndefinedBehaviorSanitizer. Assertions remain enabled.
Artifacts live under `build/tests/O0/` and `build/tests/O2/`.

- `test_crc32`: existing ISO-HDLC known-answer and empty-buffer tests.
- `test_mem`: lengths 0–600, all four source and destination alignments,
  return pointer, source preservation and destination guard bytes.
- `test_image`: full synthetic image fixtures, all public error codes,
  unaligned and truncated inputs, source/destination limits, vector/MSP/entry
  rules, checksum errors, and output/source preservation.
- `test_loader`: capacity, overlap/adjacency in both directions, odd lengths,
  unaligned buffers, source/metadata preservation, CRC failure after copy,
  safe rejection paths of the public wrapper, and validation-to-load integration.

`image_fixture.h` constructs little-endian synthetic images; it is not a
runnable Stage 2 firmware. It recomputes relevant CRCs for isolated validation
failures. The loader CRC failure test deliberately supplies an incorrect
expected CRC; it does not simulate an SDRAM controller fault.

The host suite calls `image_load_into()` with ordinary allocated buffers.
It never calls `image_load()` on a valid image or dereferences the physical
STM32 SDRAM address. `MB_HOST_TEST` substitutes a compiler barrier, not the
ARM hardware DSB. Actual target memory behavior, exception handoff and
negative hardware fault injection remain separate tests.

To choose a different host compiler use `HOST_CC=clang`. Optional sanitizer
flags can be overridden with `HOST_SANITIZERS=...`; an unsanitized run is not
an ASan/UBSan run. If ASan startup on a Linux host has PIE mapping conflicts,
try `HOST_LDFLAGS=-no-pie`.
