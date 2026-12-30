SOURCE_DIR := ../../B2W2/pinyin
include $(SOURCE_DIR)/Makefile

OBJECTS += $(BUILD_DIR)/sort.o $(BUILD_DIR)/menu.o
PATCH_OBJECTS += $(BUILD_DIR)/bag_patch.o

$(OBJECTS) $(PATCH_OBJECTS): Makefile $(SOURCE_DIR)/Makefile

$(BUILD_DIR)/sort.o: sort.S $(BUILD_DIR)/items.data
	"$(CC)" $(CFLAGS) -Wa,-I$(BUILD_DIR) -c $< -o $@

$(BUILD_DIR)/menu.o: ../memory_link/menu.c
	"$(CC)" $(CFLAGS) -mlong-calls -c $< -o $@

$(BUILD_DIR)/menu.ld: ../memory_link/symbols.ld.S Makefile
	"$(CC)" -E -P -x c -D$(GAME) $< -o $@

$(BUILD_DIR)/module.elf: private CFLAGS += -Wl,-T,$(BUILD_DIR)/menu.ld
$(BUILD_DIR)/module.elf: $(BUILD_DIR)/sort.o $(BUILD_DIR)/menu.o $(BUILD_DIR)/menu.ld

$(BUILD_DIR)/bag_patch.o: bag_patch.S
	"$(CC)" $(CFLAGS) -c $< -o $@

$(BUILD_DIR)/patches.elf: $(BUILD_DIR)/bag_patch.o
