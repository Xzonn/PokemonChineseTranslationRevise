.DEFAULT_GOAL := all

ifeq ($(strip $(DEVKITARM)),)
$(error Please set DEVKITARM)
endif

ifeq ($(filter $(GAME),D P Pt HG SS),)
$(error Unsupported GAME '$(GAME)'; expected D, P, Pt, HG or SS)
endif

PREFIX := $(DEVKITARM)/bin/arm-none-eabi-
CC := $(PREFIX)gcc
AR := $(PREFIX)ar
BUILD_DIR := build/$(GAME)
OBJECTS := $(BUILD_DIR)/transfer_save.o
CFLAGS := -g -Wall -Wextra -Werror -Os -std=gnu99 -ffreestanding -mabi=aapcs -march=armv5te -mtune=arm946e-s -mthumb -mthumb-interwork -mlong-calls -DARM9 -D__NDS__ -Iinclude -I$(DEVKITARM)/../libnds/include -I$(DEVKITARM)/../calico/include

ifneq ($(filter $(GAME),D P),)
CFLAGS += -DMON_DATA_SPECIES_EXISTS=171
else
CFLAGS += -DMON_DATA_SPECIES_EXISTS=172
endif

.PHONY: all
all: $(BUILD_DIR)/poketransfer.a

$(BUILD_DIR):
	mkdir -p $@

$(BUILD_DIR)/transfer_save.o: source/transfer_save.c include/transfer_save.h | $(BUILD_DIR)
	$(CC) $(CFLAGS) -MMD -MP -c $< -o $@

$(BUILD_DIR)/poketransfer.a: $(OBJECTS)
	$(AR) rcs $@ $^

-include $(OBJECTS:.o=.d)
