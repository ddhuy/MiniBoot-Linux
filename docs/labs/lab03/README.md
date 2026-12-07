# Lab 1.3 — Image header, CRC32 and loading

Developer implements; mentor explains, reviews and verifies. Earlier combined patch is a tested reference, not the current implementation.

| Lesson | Status |
| --- | --- |
| 1.3.1 Raw BIN vs packaged image | Passed |
| 1.3.2 Header design | Passed |
| 1.3.3 CRC32 | Passed (developer confirmation, math accelerated) |
| 1.3.4 Packaging tool | Passed functional checks; R01 build dependency open |
| 1.3.5 Validation | 1.3.5.1 architecture quiz passed; next 1.3.5.2 |
| 1.3.6 Loading | Pending |
| 1.3.7 Integration | Pending |

Validation sequence: accessible fixed header, magic/version, header CRC, supported type and bounds, payload CRC, bare-metal vector/entry/MSP contract, publish validated metadata only on success. Use buffer plus trusted available_size for host tests and Flash reuse. Never copy before validation; use overflow-safe subtraction bounds; distinguish raw image size from runtime BSS/stack. Reject unsupported types. No CPU handoff until Lab 1.4.

Sublessons: 1.3.5.1 architecture; .2 header; .3 bounds/overflow; .4 payload CRC; .5 vector/entry/MSP; .6 validated information; .7 negative tests.

See [notes](NOTES.md), [boot protocol](../../BOOT_PROTOCOL.md), [memory layout](../../MEMORY_LAYOUT.md).
