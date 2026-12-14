.DEFAULT_GOAL := all

BIN_DIR   := $(abspath $(dir $(lastword $(MAKEFILE_LIST))))
ROOT_DIR  ?= $(abspath $(BIN_DIR)/../..)
BUILD_DIR ?= $(ROOT_DIR)/build

TARGET    := $(BUILD_DIR)/payloads/baremetal/payload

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
			-ffreestanding -fno-builtin -ffunction-sections -fdata-sections \
			-MMD -MP

LDFLAGS  = $(CPU_FLAGS) -nostdlib \
			-Wl,--gc-sections -Wl,--fatal-warnings -Wl,-Map=$(TARGET).map

INCLUDES = -I ./ -I $(BIN_DIR)/include


#
SRCS := startup.S
SRCS += main.c

LDS  := linker.ld

OBJS := $(patsubst %,$(BUILD_DIR)/payloads/baremetal/%.o,$(basename $(SRCS)))


#
.PHONY: all clean image flash
.DELETE_ON_ERROR:

all: $(TARGET).bin

clean:
	@rm -rf -- "$(BUILD_DIR)/payloads/baremetal"
	@echo "==== Cleaned Bare-Metal App!"

image: $(TARGET).img

$(TARGET).img: $(TARGET).bin $(ROOT_DIR)/tools/mkimage.py Makefile
	$(PYTHON) $(ROOT_DIR)/tools/mkimage.py \
		$< \
		$@ \
		--magic 0x3149424D \
		--version 1 \
		--type 1 \
		--load-address 0xD0000000

flash: $(TARGET).img
	openocd -f board/stm32f429disc1.cfg -c "program $< verify reset exit 0x08020000"
	@echo ""

$(TARGET).bin: $(TARGET).elf
	@echo "==== $@"
	$(OBJCOPY) -O binary $< $@
	@echo ""

$(TARGET).elf: $(OBJS) $(LDS)
	@echo "==== $@"
	$(CC) $(LDFLAGS) -T $(LDS) $(OBJS) -lgcc -o $@
	@echo ""

$(BUILD_DIR)/payloads/baremetal/%.o: %.S
	@echo "==== $@"
	@mkdir -p $(dir $@)
	$(CC) $(CFLAGS) $(INCLUDES) -c $< -o $@
	@echo ""

$(BUILD_DIR)/payloads/baremetal/%.o: %.c
	@echo "==== $@"
	@mkdir -p $(dir $@)
	$(CC) $(CFLAGS) $(INCLUDES) -c $< -o $@
	@echo ""

-include $(OBJS:.o=.d)
