.DEFAULT_GOAL := all

ifeq ($(strip $(DEVKITARM)),)
$(error Please set DEVKITARM in your environment)
endif

BUILD_DIR := build/$(GAME)
PREFIX := $(DEVKITARM)/bin/arm-none-eabi-
CC := $(PREFIX)gcc
CFLAGS := -mthumb -mthumb-interwork -march=armv5te -mtune=arm946e-s -Os \
  -ffreestanding -fno-builtin -fno-unwind-tables -fno-asynchronous-unwind-tables \
  -fno-stack-protector -Wall -Werror -MMD -MP -D$(GAME)
OBJECTS := $(addprefix $(BUILD_DIR)/,parent.o dlp_server.o trampolines.o imports.o)

-include $(wildcard $(BUILD_DIR)/*.d)

.PHONY: all child
all: $(BUILD_DIR)/module.bin $(BUILD_DIR)/module.sym

child: | $(BUILD_DIR)
	"$(CC)" -march=armv5te -nostdlib -Wl,-Ttext=0x02332c40 -Wl,--entry=relay_child \
	  -DCLIENT_ARM7_OFFSET=$(CLIENT_ARM7_OFFSET) -DCLIENT_ARM9_OFFSET=0x400 \
	  -DCLIENT_ARM9_RAM=$(CLIENT_ARM9_RAM) -DCLIENT_ARM9_SIZE=$(CLIENT_ARM9_SIZE) child.S -o $(BUILD_DIR)/$(CHILD).elf
	"$(PREFIX)objcopy" -O binary -j .text $(BUILD_DIR)/$(CHILD).elf $(BUILD_DIR)/$(CHILD).bin

$(BUILD_DIR):
	mkdir -p $@

$(BUILD_DIR)/%.o: %.c Makefile | $(BUILD_DIR)
	"$(CC)" $(CFLAGS) -c $< -o $@

$(BUILD_DIR)/%.o: %.S Makefile | $(BUILD_DIR)
	"$(CC)" $(CFLAGS) -c $< -o $@

$(BUILD_DIR)/symbols.ld: symbols.ld.S Makefile | $(BUILD_DIR)
	"$(CC)" -E -P -x c -D$(GAME) $< -o $@

$(BUILD_DIR)/module.elf: $(OBJECTS) $(BUILD_DIR)/symbols.ld linker.ld
	"$(CC)" $(CFLAGS) -nostdlib -Wl,-T,$(BUILD_DIR)/symbols.ld -Wl,-T,linker.ld $(OBJECTS) -lgcc -o $@

$(BUILD_DIR)/module.bin: $(BUILD_DIR)/module.elf
	"$(PREFIX)objcopy" -O binary -j .text -j .rodata -j .data $< $@

$(BUILD_DIR)/module.sym: $(BUILD_DIR)/module.elf
	"$(PREFIX)nm" -n $< > $@
