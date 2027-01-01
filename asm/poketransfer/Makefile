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
LD := $(PREFIX)ld
OBJCOPY := $(PREFIX)objcopy
PYTHON ?= python
BUILD_DIR := build/$(GAME)
OBJECTS := $(BUILD_DIR)/transfer_save.o $(BUILD_DIR)/transfer_wireless.o $(BUILD_DIR)/transfer_protocol.o $(BUILD_DIR)/transfer_client.o $(BUILD_DIR)/transfer_client_entry.o $(BUILD_DIR)/transfer_client_application.o $(BUILD_DIR)/transfer_client_text.o $(BUILD_DIR)/transfer_characters.o $(BUILD_DIR)/transfer_receiver.o
OBJECTS += $(BUILD_DIR)/transfer_download.o $(BUILD_DIR)/transfer_reset.o $(BUILD_DIR)/transfer_reset_arm9.o $(BUILD_DIR)/transfer_reset_arm7.o $(BUILD_DIR)/transfer_mp_arm7.o
CFLAGS := -g -Wall -Wextra -Werror -Os -std=gnu99 -ffreestanding -mabi=aapcs -march=armv5te -mtune=arm946e-s -mthumb -mthumb-interwork -mlong-calls -DARM9 -D__NDS__ -Iinclude -I$(DEVKITARM)/../libnds/include -I$(DEVKITARM)/../calico/include
CFLAGS += -DGAME_$(GAME) -DAPP_OVERLAY_ID=$(APP_OVERLAY_ID)

ifneq ($(filter $(GAME),D P),)
MENU_SYMBOLS := symbols_menu_DP.ld
else ifeq ($(GAME),Pt)
MENU_SYMBOLS := symbols_menu_Pt.ld
else ifeq ($(GAME),SS)
MENU_SYMBOLS := symbols_menu_SS.ld symbols_menu_HGSS.ld
else
MENU_SYMBOLS := symbols_menu_HGSS.ld
endif

ifneq ($(filter $(GAME),HG SS),)
WIRELESS_SYMBOLS := symbols_wireless_HGSS.ld
else
WIRELESS_SYMBOLS := symbols_wireless_$(GAME).ld
endif

ifneq ($(filter $(GAME),D P),)
CFLAGS += -DMON_DATA_SPECIES_EXISTS=171
else
CFLAGS += -DMON_DATA_SPECIES_EXISTS=172
endif

.PHONY: all
all: $(BUILD_DIR)/poketransfer.a

.PHONY: menu
menu: $(BUILD_DIR)/menu.bin $(BUILD_DIR)/application.bin

$(BUILD_DIR):
	mkdir -p $@

$(BUILD_DIR)/transfer_save.o: source/transfer_save.c include/transfer_save.h | $(BUILD_DIR)
	$(CC) $(CFLAGS) -MMD -MP -c $< -o $@

$(BUILD_DIR)/poketransfer.a: $(OBJECTS)
	$(AR) rcs $@ $^

$(BUILD_DIR)/%.o: source/%.c include/transfer_menu.h | $(BUILD_DIR)
	$(CC) $(CFLAGS) -MMD -MP -c $< -o $@

$(BUILD_DIR)/menu_icon.o: source/menu_icon.s | $(BUILD_DIR)
	$(CC) -c -mthumb $< -o $@

$(BUILD_DIR)/transfer_client_entry.o: source/transfer_client_entry.s | $(BUILD_DIR)
	$(CC) -c -march=armv5te $< -o $@

$(BUILD_DIR)/transfer_reset_arm9.o: source/transfer_reset_arm9.s | $(BUILD_DIR)
	$(CC) -c -march=armv5te $< -o $@

$(BUILD_DIR)/transfer_%_arm7.o: source/transfer_%_arm7.s | $(BUILD_DIR)
	$(CC) -c -x assembler-with-cpp -DGAME_$(GAME) -march=armv4t -mtune=arm7tdmi $< -o $@

build/characters.bin: ../../scripts/create_transfer_characters.py ../../files/CharTable.txt | $(BUILD_DIR)
	$(PYTHON) ../../scripts/create_transfer_characters.py ../../files/CharTable.txt $@

$(BUILD_DIR)/transfer_characters.o: source/transfer_characters.s build/characters.bin | $(BUILD_DIR)
	$(CC) -c -march=armv5te $< -o $@

build/receiver_messages.bin: ../../scripts/create_transfer_receiver_texts.py ../../texts/poketransfer/zh_Hans/receiver.txt | $(BUILD_DIR)
	$(PYTHON) ../../scripts/create_transfer_receiver_texts.py ../../texts/poketransfer/zh_Hans/receiver.txt $@

$(BUILD_DIR)/transfer_characters.o: build/receiver_messages.bin

$(BUILD_DIR)/menu.elf: $(BUILD_DIR)/transfer_menu.o $(BUILD_DIR)/menu_icon.o menu.ld $(MENU_SYMBOLS)
	$(LD) -T menu.ld -T $(firstword $(MENU_SYMBOLS)) --defsym MENU_EXTENSION_BASE=$(MENU_EXTENSION_BASE) --defsym TransferOverlay_Entry=0x02250000 -Map $(BUILD_DIR)/menu.map -o $@ $(BUILD_DIR)/transfer_menu.o $(BUILD_DIR)/menu_icon.o

$(BUILD_DIR)/application.elf: $(BUILD_DIR)/transfer_application.o $(OBJECTS) $(BUILD_DIR)/menu.elf application.ld client_symbols.ld $(MENU_SYMBOLS) $(WIRELESS_SYMBOLS) symbols_$(GAME).ld
	$(CC) -nostdlib -mthumb -Wl,-T,application.ld,-T,client_symbols.ld,-T,$(firstword $(MENU_SYMBOLS)),-T,symbols_$(GAME).ld,-T,$(WIRELESS_SYMBOLS),--just-symbols=$(BUILD_DIR)/menu.elf,--defsym,NativeMenu_Template=$(MENU_TEMPLATE),-Map,$(BUILD_DIR)/application.map -o $@ $(BUILD_DIR)/transfer_application.o $(OBJECTS) -lc -lgcc

$(BUILD_DIR)/%.bin: $(BUILD_DIR)/%.elf
	$(OBJCOPY) -O binary $< $@

-include $(wildcard $(BUILD_DIR)/*.d)
