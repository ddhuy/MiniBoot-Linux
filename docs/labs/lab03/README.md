# Lab 1.3 — Image header, CRC32 and loading

Developer implements; mentor explains, reviews and verifies. Earlier combined patch is a tested reference, not the current implementation.

| Lesson | Status |
| --- | --- |
| 1.3.1 Raw BIN vs packaged image | Passed |
| 1.3.2 Header design | Passed |
| 1.3.3 CRC32 | Passed (developer confirmation, math accelerated) |
| 1.3.4 Packaging tool | Passed; child image dependency fixed |
| 1.3.5 Validation | Implemented; positive hardware passed |
| 1.3.6 Loading | Implemented; positive hardware passed |
| 1.3.7 Integration | Development milestone closed; host regression passed, negative hardware tests open |

Validation sequence: accessible fixed header, magic/version, header CRC, supported type and bounds, payload CRC, bare-metal vector/entry/MSP contract, publish validated metadata only on success. Use buffer plus trusted source_capacity for host tests and Flash reuse. Never copy before validation; use overflow-safe subtraction bounds; distinguish raw image size from runtime BSS/stack. Reject unsupported types. No CPU handoff until Lab 1.4.

Sublessons: 1.3.5.1 architecture; .2 header; .3 bounds/overflow; .4 payload CRC; .5 vector/entry/MSP; .6 validated information; .7 negative tests.

See [notes](NOTES.md), [boot protocol](../../BOOT_PROTOCOL.md), [memory layout](../../MEMORY_LAYOUT.md).


Loader sublessons: 1.3.6.1 architecture; .2 memory copy; .3 destination CRC and barriers; .4 implementation and host testing; .5 hardware verification. Integration: 1.3.7.1 dependencies; .2 coordinator and error propagation; .3 acceptance and closure. Next [Lab 1.4](../lab04/README.md). See notes for outstanding tests and build findings.

Phase 1 follow-up: host regression and clean parallel build verified; see [notes](NOTES.md) and [Lab 1.4 evidence](../lab04/NOTES.md).
