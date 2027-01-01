.DEFAULT_GOAL := all

ifeq ($(strip $(DEVKITARM)),)
$(error Please set DEVKITARM in your environment)
endif

SOURCE_DIR ?= .
VPATH := $(SOURCE_DIR)
include ../pinyin_keyboard/common/config.mk
KEYBOARD_ELF := ../pinyin_keyboard/build/$(OVERLAY_NAME).elf
BUILD_DIR := build/$(GAME)
PREFIX := $(DEVKITARM)/bin/arm-none-eabi-
CC := $(PREFIX)gcc

CFLAGS := -mthumb -mthumb-interwork -march=armv5te -mtune=arm946e-s -Os \
  -ffreestanding -fno-builtin -fno-unwind-tables -fno-asynchronous-unwind-tables \
  -fno-stack-protector -ffunction-sections -fdata-sections -Wall -Werror -MMD -MP \
  -I"$(DEVKITARM)/../libnds/include" -I"$(DEVKITARM)/../calico/include" -DARM9 -D$(GAME)
EXTRA_OBJECTS ?= gts.o
PATCH_OBJECTS := $(addprefix $(BUILD_DIR)/,font.o menu.o status_icons.o pal_park.o pal_park_patches.o pal_park_table.o $(EXTRA_OBJECTS))
PATCH_OBJECTS += $(addprefix $(BUILD_DIR)/,imports.o pokemon_name.o name_patches.o name_intro.o name_options.o)

$(PATCH_OBJECTS) $(BUILD_DIR)/patches.ld: Makefile $(SOURCE_DIR)/Makefile | $(BUILD_DIR)
$(BUILD_DIR)/name_intro.o: CFLAGS += -fno-jump-tables
$(BUILD_DIR)/name_options.o: CFLAGS += -D__NDS__

-include $(wildcard $(BUILD_DIR)/*.d)

.PHONY: all clean
all: $(BUILD_DIR)/patches.elf

clean:
	$(RM) -r build

$(BUILD_DIR):
	mkdir -p $@

$(BUILD_DIR)/%.o: %.c
	"$(CC)" $(CFLAGS) -c $< -o $@

$(BUILD_DIR)/%.o: %.S
	"$(CC)" $(CFLAGS) -c $< -o $@

$(BUILD_DIR)/patches.ld: $(SOURCE_DIR)/patches.ld.S
	"$(CC)" -E -P -x c -D$(GAME) $< -o $@

$(BUILD_DIR)/patches.elf: $(PATCH_OBJECTS) $(BUILD_DIR)/patches.ld symbols_$(GAME).x $(KEYBOARD_ELF) $(if $(filter P,$(GAME)),symbols_D.x) $(if $(filter SS,$(GAME)),symbols_HG.x)
	"$(PREFIX)ld" --use-blx --just-symbols=$(KEYBOARD_ELF) -T symbols_$(GAME).x -T $(BUILD_DIR)/patches.ld $(PATCH_OBJECTS) -o $@
