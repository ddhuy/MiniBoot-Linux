.DEFAULT_GOAL := all

BIN_DIR   := $(abspath $(dir $(lastword $(MAKEFILE_LIST))))
ROOT_DIR  ?= $(abspath $(BIN_DIR)/..)
BUILD_DIR ?= $(ROOT_DIR)/build

TARGET    := $(BUILD_DIR)/bootloader/miniboot

# Layers, like U-Boot: arch (CPU core) <- soc (chip) <- board (PCB).
# Code includes "arch/...", "soc/..." and "board.h"; these variables pick which.
ARCH  ?= cortex-m4
SOC   ?= stm32f429
BOARD ?= stm32f429i-disc1

#
include $(ROOT_DIR)/mk/toolchain.mk


#
# Base settings
#
CPU_FLAGS := -mcpu=cortex-m4 -mthumb -mfloat-abi=soft

CFLAGS   = $(CPU_FLAGS) -O0 -g3 \
			-Wall -Wextra -Wmissing-prototypes \
			-Wpedantic -Wpointer-arith -Wcast-qual -Wconversion \
			-ffreestanding -fno-builtin -ffunction-sections -fdata-sections \
			-MMD -MP

LDFLAGS  = $(CPU_FLAGS) -nostdlib \
			-Wl,--gc-sections -Wl,--fatal-warnings -Wl,-Map=$(TARGET).map

# Lab 1.4.9.3: retain the uncalled trampoline for ELF inspection.
# Remove this flag when the boot coordinator references arch_handoff.
LDFLAGS += -Wl,--undefined=arch_handoff

INCLUDES = -I ./ -I $(BIN_DIR)/include


#
# Bootloader
#
SRCS := arch/arm/$(ARCH)/startup.S
SRCS += arch/arm/$(ARCH)/handoff.S

SRCS += arch/arm/$(ARCH)/mpu.c
SRCS += board/$(BOARD)/clock.c
SRCS += board/$(BOARD)/memory.c
SRCS += common/main.c
SRCS += common/image.c
SRCS += common/loader.c
SRCS += common/boot.c
SRCS += drivers/gpio/gpio.c drivers/sdram/sdram.c
SRCS += lib/crc32.c
SRCS += lib/mem.c

LDS  := board/$(BOARD)/linker.ld

OBJS := $(patsubst %,$(BUILD_DIR)/bootloader/%.o,$(basename $(SRCS)))


#
.PHONY: all flash clean

all: $(TARGET).bin

flash: $(TARGET).elf
	openocd -f board/stm32f429disc1.cfg -c "program $< verify reset exit"
	@echo ""

clean:
	@rm -rf -- "$(BUILD_DIR)/bootloader"
	@echo "==== Cleaned Bootloader!"

$(TARGET).bin: $(TARGET).elf
	@echo "==== $@"
	$(OBJCOPY) -O binary $< $@
	@echo ""

$(TARGET).elf: $(OBJS) $(LDS)
	@echo "==== $@"
	$(CC) $(LDFLAGS) -T $(LDS) $(OBJS) -lgcc -o $@
	@echo ""

$(BUILD_DIR)/bootloader/%.o: %.S
	@echo "==== $@"
	@mkdir -p $(dir $@)
	$(CC) $(CFLAGS) $(INCLUDES) -c $< -o $@
	@echo ""

$(BUILD_DIR)/bootloader/%.o: %.c
	@echo "==== $@"
	@mkdir -p $(dir $@)
	$(CC) $(CFLAGS) $(INCLUDES) -c $< -o $@
	@echo ""

-include $(OBJS:.o=.d)
