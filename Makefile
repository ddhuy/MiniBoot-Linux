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
.PHONY: all bootloader flash_bl image payload flash_pl test clean

all: bootloader image

bootloader:
	$(MAKE) -C bootloader

flash_bl: bootloader
	$(MAKE) -C bootloader flash

payload:
	$(MAKE) -C payloads/$(PAYLOAD)

image: payload
	$(MAKE) -C payloads/$(PAYLOAD) image

flash_pl: image
	$(MAKE) -C payloads/$(PAYLOAD) flash

test:
	$(MAKE) -C tests test

clean:
	@rm -rf -- "$(BUILD_DIR)"
	@echo "==== Cleaned All Targets!"
