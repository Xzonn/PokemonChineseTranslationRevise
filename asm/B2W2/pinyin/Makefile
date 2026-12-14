.DEFAULT_GOAL := all

ifeq ($(strip $(DEVKITARM)),)
$(error Please set DEVKITARM in your environment)
endif

ifeq ($(GAME),B2)
ADDRESS := 0x021FCA20
AP_HOOK_ADDRESS := 0x02004EA4
AP_CODE_ADDRESS := 0x02093190
else ifeq ($(GAME),W2)
ADDRESS := 0x021FCA40
AP_HOOK_ADDRESS := 0x02004EA4
AP_CODE_ADDRESS := 0x02093190
else ifeq ($(GAME),B)
ADDRESS := 0x02213B80
AP_HOOK_ADDRESS := 0x02079024
AP_CODE_ADDRESS := 0x02004224
else ifeq ($(GAME),W)
ADDRESS := 0x02213BA0
AP_HOOK_ADDRESS := 0x0207903C
AP_CODE_ADDRESS := 0x02004230
else
$(error GAME must be B, W, B2 or W2)
endif

SOURCE_DIR ?= .
BUILD_DIR := build/$(GAME)
PREFIX := $(DEVKITARM)/bin/arm-none-eabi-
CC := $(PREFIX)gcc
OBJCOPY := $(PREFIX)objcopy
NM := $(PREFIX)nm
PINYIN_DIR := ../../pinyin_keyboard/overlay

CFLAGS := -mthumb -mthumb-interwork -march=armv5te -mtune=arm946e-s -Os \
  -ffreestanding -fno-builtin -fno-unwind-tables -fno-asynchronous-unwind-tables \
  -fno-stack-protector -Wall -Werror -MMD -MP \
  -I"$(DEVKITARM)/../libnds/include" -I"$(DEVKITARM)/../calico/include" -I$(PINYIN_DIR)/include -D$(GAME)
OBJECTS := $(BUILD_DIR)/native_pinyin.o $(BUILD_DIR)/native_namein.o $(BUILD_DIR)/pokemon_name.o $(BUILD_DIR)/font_runtime.o $(BUILD_DIR)/hooks.o $(BUILD_DIR)/imports.o $(BUILD_DIR)/ap.o
PATCH_OBJECTS := $(BUILD_DIR)/font.o $(BUILD_DIR)/patches.o $(BUILD_DIR)/sort_patches.o

$(OBJECTS) $(PATCH_OBJECTS): $(SOURCE_DIR)/Makefile

-include $(wildcard $(BUILD_DIR)/*.d)

.PHONY: all
all: $(BUILD_DIR)/module.bin $(BUILD_DIR)/module.sym $(BUILD_DIR)/patches.elf

$(BUILD_DIR)/native_pinyin.o: $(PINYIN_DIR)/src/native_pinyin.c $(PINYIN_DIR)/include/native_pinyin.h
	"$(CC)" $(CFLAGS) -c $< -o $@

$(BUILD_DIR)/native_namein.o: $(SOURCE_DIR)/native_namein.c $(PINYIN_DIR)/include/native_pinyin.h
	"$(CC)" $(CFLAGS) -c $< -o $@

$(BUILD_DIR)/pokemon_name.o: $(SOURCE_DIR)/pokemon_name.c
	"$(CC)" $(CFLAGS) -c $< -o $@

$(BUILD_DIR)/font_runtime.o: $(SOURCE_DIR)/font_runtime.c
	"$(CC)" $(CFLAGS) -c $< -o $@

$(BUILD_DIR)/hooks.o: $(SOURCE_DIR)/hooks.S $(BUILD_DIR)/pinyin_table.data $(BUILD_DIR)/hiragana.data $(BUILD_DIR)/katakana.data
	"$(CC)" $(CFLAGS) -Wa,-I$(BUILD_DIR) -c $< -o $@

$(BUILD_DIR)/imports.o: $(SOURCE_DIR)/imports.c
	"$(CC)" $(CFLAGS) -c $< -o $@

$(BUILD_DIR)/font.o: $(SOURCE_DIR)/font.S
	"$(CC)" $(CFLAGS) -c $< -o $@

$(BUILD_DIR)/patches.o: $(SOURCE_DIR)/patches.S
	"$(CC)" $(CFLAGS) -c $< -o $@

$(BUILD_DIR)/sort_patches.o: $(SOURCE_DIR)/sort_patches.S
	"$(CC)" $(CFLAGS) -c $< -o $@

$(BUILD_DIR)/patches.ld: $(SOURCE_DIR)/patches.ld.S
	"$(CC)" -E -P -x c -D$(GAME) $< -o $@

$(BUILD_DIR)/ap.o: ../ap.S
	"$(CC)" $(CFLAGS) -D$(GAME) -c $< -o $@

$(BUILD_DIR)/module.elf: $(OBJECTS) $(SOURCE_DIR)/linker.ld symbols_$(GAME).x
	"$(CC)" $(CFLAGS) -nostdlib -Wl,-Ttext=$(ADDRESS) -Wl,-T,$(SOURCE_DIR)/linker.ld -Wl,-T,symbols_$(GAME).x -Wl,--defsym=AP_HOOK_ADDRESS=$(AP_HOOK_ADDRESS),--defsym=AP_CODE_ADDRESS=$(AP_CODE_ADDRESS) $(OBJECTS) -lgcc -o $@

$(BUILD_DIR)/patches.elf: $(PATCH_OBJECTS) $(BUILD_DIR)/patches.ld $(BUILD_DIR)/module.elf
	"$(PREFIX)ld" -T $(BUILD_DIR)/patches.ld --just-symbols=$(BUILD_DIR)/module.elf $(PATCH_OBJECTS) -o $@

$(BUILD_DIR)/module.bin: $(BUILD_DIR)/module.elf
	"$(OBJCOPY)" -O binary -j .text -j .rodata -j .data $< $@

$(BUILD_DIR)/module.sym: $(BUILD_DIR)/module.elf
	"$(NM)" -n $< > $@
