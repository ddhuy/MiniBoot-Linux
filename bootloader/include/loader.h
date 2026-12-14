#ifndef MINIBOOT_LOADER_H
#define MINIBOOT_LOADER_H


struct image_info;


/**
 * 
 */
enum loader_error
{
    LOADER_OK             =  0,
    LOADER_ERR_ARGUMENT   = -1,
    LOADER_ERR_DEST_ADDR  = -2,
    LOADER_ERR_SIZE       = -3,
    LOADER_ERR_OVERLAP    = -4,
    LOADER_ERR_DEST_CRC   = -5
};


/**
 * Load a validated bare-metal image into SDRAM.
 *
 * info must originate from a successful image_validate()
 * call and must remain unchanged during loading.
 *
 * The source payload must remain readable and stable.
 * SDRAM must already be initialized and writable.
 *
 * Source and destination regions must not overlap.
 * The metadata object must not overlap the destination.
 *
 * On success, the destination contains the loaded
 * payload with a matching CRC32.
 *
 * On failure, the destination must not be executed.
 * A CRC32 failure may leave modified destination bytes.
 *
 * This function does not execute the image or modify
 * MSP, VTOR or other CPU handoff state.
 */
int image_load(const struct image_info *info);

#endif /* MINIBOOT_LOADER_H */