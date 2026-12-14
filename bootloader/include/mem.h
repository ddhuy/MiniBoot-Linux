#ifndef MINIBOOT_MEM_H
#define MINIBOOT_MEM_H

#include <stddef.h>

/**
 * Copy n bytes from src to dest.
 *
 * Source and destination regions must not overlap.
 * Both regions must be valid for their respective accesses.
 *
 * Returns the original destination pointer.
 */
void *mb_memcpy(
    void *dest,
    const void *src,
    size_t n
);

#endif /* MINIBOOT_MEM_H */