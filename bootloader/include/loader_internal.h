#ifndef MINIBOOT_LOADER_INTERNAL_H
#define MINIBOOT_LOADER_INTERNAL_H

#include <stddef.h>

struct image_info;

int image_load_into(
    void *destination,
    size_t destination_capacity,
    const struct image_info *info
);

#endif /* MINIBOOT_LOADER_INTERNAL_H */