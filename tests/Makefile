.DEFAULT_GOAL := test

ROOT_DIR  ?= $(abspath $(dir $(lastword $(MAKEFILE_LIST)))/..)
BUILD_DIR ?= $(ROOT_DIR)/build

# Host compiler only: do not inherit the target cross compiler or CPU flags.
HOST_CC         ?= cc
HOST_CFLAGS     ?= -std=c11 -g -Wall -Wextra -Werror -Wpedantic -Wconversion -Wcast-qual -Wpointer-arith -Wmissing-prototypes
HOST_SANITIZERS ?= -fsanitize=address,undefined -fno-sanitize-recover=all -fno-omit-frame-pointer
HOST_LDFLAGS    ?=

INCLUDES := -I"$(ROOT_DIR)/bootloader/include" -DMB_HOST_TEST
CRC      := $(ROOT_DIR)/bootloader/lib/crc32.c
MEM      := $(ROOT_DIR)/bootloader/lib/mem.c
IMAGE    := $(ROOT_DIR)/bootloader/common/image.c
LOADER   := $(ROOT_DIR)/bootloader/common/loader.c

.PHONY: test

# Always rebuild tests so changes to flags or headers cannot reuse stale tests.
test:
	@set -eu; \
	for opt in 0 2; do \
		out="$(BUILD_DIR)/tests/O$$opt"; \
		mkdir -p "$$out"; \
		echo "==== Host tests -O$$opt"; \
		$(HOST_CC) $(HOST_CFLAGS) -O$$opt -UNDEBUG $(HOST_SANITIZERS) $(INCLUDES) test_crc32.c "$(CRC)" $(HOST_LDFLAGS) -o "$$out/test_crc32"; \
		$(HOST_CC) $(HOST_CFLAGS) -O$$opt -UNDEBUG $(HOST_SANITIZERS) $(INCLUDES) test_mem.c "$(MEM)" $(HOST_LDFLAGS) -o "$$out/test_mem"; \
		$(HOST_CC) $(HOST_CFLAGS) -O$$opt -UNDEBUG $(HOST_SANITIZERS) $(INCLUDES) test_image.c "$(IMAGE)" "$(MEM)" "$(CRC)" $(HOST_LDFLAGS) -o "$$out/test_image"; \
		$(HOST_CC) $(HOST_CFLAGS) -O$$opt -UNDEBUG $(HOST_SANITIZERS) $(INCLUDES) test_loader.c "$(LOADER)" "$(IMAGE)" "$(MEM)" "$(CRC)" $(HOST_LDFLAGS) -o "$$out/test_loader"; \
		"$$out/test_crc32"; \
		"$$out/test_mem"; \
		"$$out/test_image"; \
		"$$out/test_loader"; \
	done
