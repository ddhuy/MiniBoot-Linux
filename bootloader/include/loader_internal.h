#ifndef MINIBOOT_LOADER_INTERNAL_H
#define MINIBOOT_LOADER_INTERNAL_H

#include <stddef.h>

struct image_info;

/**
 * Internal copy-and-verify core; the caller selects the destination.
 *
 * For a valid request, destination_capacity is the actual permitted
 * readable/writable extent at destination. info is a readable, stable
 * object, and its payload points to at least payload_size readable bytes.
 * The payload must remain unchanged until verification finishes.
 * Source, destination and metadata must not overlap in a way that
 * allows copying to modify the source or metadata. Memory ranges must
 * be valid and non-wrapping; no concurrent writes or aliased mappings.
 *
 * Returns a loader_error (see loader.h). Argument, size and source/
 * destination overlap errors do not write destination bytes. A CRC
 * mismatch occurs after copying and can leave the destination modified.
 * No rollback, CPU handoff or hardware initialization is performed.
 *
 * This core does not validate image format, type, load_addr, entry or
 * MSP. Production callers must use image_load() with validated metadata.
 * Host tests may supply synthetic metadata and ordinary writable buffers.
 */
int image_load_into(
    void *destination,
    size_t destination_capacity,
    const struct image_info *info
);

#endif /* MINIBOOT_LOADER_INTERNAL_H */
