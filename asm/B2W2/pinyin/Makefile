.DEFAULT_GOAL := all

ifeq ($(strip $(DEVKITARM)),)
$(error Please set DEVKITARM in your environment)
endif

ifeq ($(GAME),B2)
ADDRESS := 0x021FCA20
else ifeq ($(GAME),W2)
ADDRESS := 0x021FCA40
else ifeq ($(GAME),B)
ADDRESS := 0x02213B80
else ifeq ($(GAME),W)
ADDRESS := 0x02213BA0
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
  -fno-stack-protector -Wall -Werror \
  -I"$(DEVKITARM)/../libnds/include" -I"$(DEVKITARM)/../calico/include" -I$(PINYIN_DIR)/include -D$(GAME)
OBJECTS := $(BUILD_DIR)/native_pinyin.o $(BUILD_DIR)/native_namein.o $(BUILD_DIR)/hooks.o $(BUILD_DIR)/imports.o

.PHONY: all
all: $(BUILD_DIR)/module.bin $(BUILD_DIR)/module.sym

$(BUILD_DIR)/native_pinyin.o: $(PINYIN_DIR)/src/native_pinyin.c $(PINYIN_DIR)/include/native_pinyin.h
	"$(CC)" $(CFLAGS) -c $< -o $@

$(BUILD_DIR)/native_namein.o: $(SOURCE_DIR)/native_namein.c $(PINYIN_DIR)/include/native_pinyin.h
	"$(CC)" $(CFLAGS) -c $< -o $@

$(BUILD_DIR)/hooks.o: $(SOURCE_DIR)/hooks.S $(BUILD_DIR)/pinyin_table.data $(BUILD_DIR)/hiragana.data $(BUILD_DIR)/katakana.data
	"$(CC)" $(CFLAGS) -Wa,-I$(BUILD_DIR) -c $< -o $@

$(BUILD_DIR)/imports.o: $(SOURCE_DIR)/imports.c
	"$(CC)" $(CFLAGS) -c $< -o $@

$(BUILD_DIR)/module.elf: $(OBJECTS) $(SOURCE_DIR)/linker.ld symbols_$(GAME).x
	"$(CC)" $(CFLAGS) -nostdlib -Wl,-Ttext=$(ADDRESS) -Wl,-T,$(SOURCE_DIR)/linker.ld -Wl,-T,symbols_$(GAME).x $(OBJECTS) -lgcc -o $@

$(BUILD_DIR)/module.bin: $(BUILD_DIR)/module.elf
	"$(OBJCOPY)" -O binary -j .text -j .rodata -j .data $< $@

$(BUILD_DIR)/module.sym: $(BUILD_DIR)/module.elf
	"$(NM)" -n $< > $@
