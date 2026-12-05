#ifndef MINIBOOT_MPU_H
#define MINIBOOT_MPU_H
#include <stdint.h>
/* Fresh-reset privileged Thread-mode contract; no existing active MPU. */
int mpu_configure_sdram(void);
#endif
