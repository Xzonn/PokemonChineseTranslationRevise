.DEFAULT_GOAL := all
BUILD_DIR := build/$(GAME)
PREFIX := $(DEVKITARM)/bin/arm-none-eabi-
CC := $(PREFIX)gcc
CFLAGS := -march=armv5te -mtune=arm946e-s -mthumb -mthumb-interwork -mlong-calls -Os \
  -ffreestanding -fno-builtin -fno-unwind-tables -fno-asynchronous-unwind-tables \
  -DARM9 -D__NDS__ -D$(GAME) -I$(DEVKITARM)/../libnds/include -I$(DEVKITARM)/../calico/include \
  -Wall -Werror -MMD -MP
OBJECTS := $(addprefix $(BUILD_DIR)/,application.o transfer_receiver.o transfer_wireless.o transfer_download.o transfer_protocol.o client.o)

-include $(wildcard $(BUILD_DIR)/*.d)

.PHONY: all
all: $(BUILD_DIR)/menu.elf $(BUILD_DIR)/application.elf

$(BUILD_DIR):
	mkdir -p $@

$(BUILD_DIR)/%.o: %.c Makefile | $(BUILD_DIR)
	"$(CC)" $(CFLAGS) -c $< -o $@

$(BUILD_DIR)/symbols.ld: symbols.ld.S Makefile | $(BUILD_DIR)
	"$(CC)" -E -P -x c -D$(GAME) $< -o $@

$(BUILD_DIR)/menu.elf: $(BUILD_DIR)/menu.o $(BUILD_DIR)/symbols.ld linker.ld
	"$(CC)" $(CFLAGS) -nostdlib -Wl,-T,$(BUILD_DIR)/symbols.ld -Wl,--defsym=BASE=MenuExtension -Wl,-T,linker.ld $< -lgcc -o $@

$(BUILD_DIR)/application.elf: $(OBJECTS) $(BUILD_DIR)/symbols.ld linker.ld
	"$(CC)" $(CFLAGS) -nostdlib -Wl,-T,$(BUILD_DIR)/symbols.ld -Wl,--defsym=BASE=LinkApplication -Wl,-T,linker.ld $(OBJECTS) -lc -lgcc -o $@
