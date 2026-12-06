#ifndef MINIBOOT_CRC32_H
#define MINIBOOT_CRC32_H

#include <stddef.h>
#include <stdint.h>

/*
 * CRC-32/ISO-HDLC, compatible with Python zlib.crc32().
 * Computes CRC32 over exactly size bytes.
 */
uint32_t crc32_compute(const void *data, size_t size);

#endif /* MINIBOOT_CRC32_H */
