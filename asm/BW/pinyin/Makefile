SOURCE_DIR := ../../B2W2/pinyin
include $(SOURCE_DIR)/Makefile

OBJECTS += $(BUILD_DIR)/sort.o
PATCH_OBJECTS += $(BUILD_DIR)/bag_patch.o

$(OBJECTS) $(PATCH_OBJECTS): Makefile $(SOURCE_DIR)/Makefile

$(BUILD_DIR)/sort.o: sort.S $(BUILD_DIR)/items.data
	"$(CC)" $(CFLAGS) -Wa,-I$(BUILD_DIR) -c $< -o $@

$(BUILD_DIR)/module.elf: $(BUILD_DIR)/sort.o

$(BUILD_DIR)/bag_patch.o: bag_patch.S
	"$(CC)" $(CFLAGS) -c $< -o $@

$(BUILD_DIR)/patches.elf: $(BUILD_DIR)/bag_patch.o
