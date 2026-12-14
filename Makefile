.DEFAULT_GOAL := all

ROOT_DIR  := $(abspath $(dir $(lastword $(MAKEFILE_LIST))))
BUILD_DIR := $(ROOT_DIR)/build

# Layers, like U-Boot: arch (CPU core) <- soc (chip) <- board (PCB).
# Code includes "arch/...", "soc/..." and "board.h"; these variables pick which.
ARCH  ?= cortex-m4
SOC   ?= stm32f429
BOARD ?= stm32f429i-disc1

# 
export ROOT_DIR BUILD_DIR
export ARCH SOC BOARD

#
PAYLOAD ?= baremetal

# 
.PHONY: all bootloader flash_bl image payload clean

all: bootloader payload image

bootloader:
	$(MAKE) -C bootloader

flash_bl:
	$(MAKE) -C bootloader flash

payload:
	$(MAKE) -C payloads/$(PAYLOAD)

image:
	$(MAKE) -C payloads/$(PAYLOAD) image

flash_pl:
	$(MAKE) -C payloads/$(PAYLOAD) flash

clean:
	@rm -rf -- "$(BUILD_DIR)"
	@echo "==== Cleaned All Targets!"
