gen4_games := $(filter D P Pt HG SS,$(patsubst out/Patch-%.xzp,%,$(MAKECMDGOALS))) $(if $(filter DP,$(MAKECMDGOALS)),D P) $(if $(filter HGSS,$(MAKECMDGOALS)),HG SS) $(foreach game,D P Pt HG SS,$(if $(filter out/$(game)/%,$(MAKECMDGOALS)),$(game)))
ifeq ($(strip $(MAKECMDGOALS)),)
gen4_games := D P Pt HG SS
endif
ifneq ($(filter all gen4,$(MAKECMDGOALS)),)
gen4_games := D P Pt HG SS
endif
gen4_games := $(sort $(gen4_games) $(if $(filter P,$(gen4_games)),D) $(if $(filter SS,$(gen4_games)),HG) $(if $(filter out/Aikotoba-DP.txt,$(MAKECMDGOALS)),D) $(if $(filter out/Aikotoba-Pt.txt,$(MAKECMDGOALS)),Pt))

gen4_common := scripts/gen4_build.py scripts/build_common.py requirements.txt scripts/gen4.mk
gen4_text := scripts/gen4_text.py scripts/merge_messages.py scripts/helper.py scripts/create_pinyin_table.py files/CharTable.txt
gen4_font_DP := graphic/font.narc
gen4_font_Pt := graphic/pl_font.narc
gen4_font_HGSS := a/0/1/6
gen4_message_DP := msgdata/msg.narc
gen4_message_Pt := msgdata/pl_msg.narc
gen4_message_HGSS := a/0/2/7

ifneq ($(strip $(gen4_games)),)
ifndef GEN4_PREBUILT_FONTS
gen4_font_inputs := $(shell "$(PYTHON)" scripts/gen4_build.py font-inputs)
ifneq ($(.SHELLSTATUS),0)
$(error Failed to read font inputs)
endif
endif
endif

.PHONY: gen4 DP Pt HGSS D P HG SS japanese-names gen4-check-version gen4-check-compile
gen4: DP Pt HGSS japanese-names
DP: D P
HGSS: HG SS
D P Pt HG SS: %: out/Patch-%.xzp
japanese-names: out/Patches-J.zip

temp/DP/messages.txt temp/Pt/messages.txt temp/HGSS/messages.txt &: gen4-check-version
	XZ_PATCH_JAPANESE=0 "$(PYTHON)" scripts/merge_messages.py

temp/DP/messages_J.txt temp/Pt/messages_J.txt temp/HGSS/messages_J.txt &: gen4-check-version
	XZ_PATCH_JAPANESE=1 "$(PYTHON)" scripts/merge_messages.py

define GEN4_JAPANESE
out/$(1)_J/data/$(gen4_message_$(1)): original_files/$(1)/data/$(gen4_message_$(1)) temp/$(1)/messages_J.txt $$(gen4_text) $$(gen4_common)
	"$$(PYTHON)" scripts/gen4_build.py archive $(1)_J $(gen4_message_$(1))
endef

$(foreach group,DP Pt HGSS,$(eval $(call GEN4_JAPANESE,$(group))))

out/Patches-J.zip: $(foreach group,DP Pt HGSS,out/$(group)_J/data/$(gen4_message_$(group))) $(gen4_common)
	"$(PYTHON)" scripts/gen4_build.py japanese-names

define GEN4_KEYBOARD
gen4_keyboard_$(1) := $$(addprefix asm/pinyin_keyboard/build/$(2)_overlay_,$(3).elf $(3).bin ldr.elf ldr.bin)
$$(gen4_keyboard_$(1)) &: gen4-check-compile
	$$(MAKE) --no-print-directory -C asm/pinyin_keyboard GAME=$(1)
endef

$(eval $(call GEN4_KEYBOARD,D,D,0000))
$(eval $(call GEN4_KEYBOARD,P,P,0000))
$(eval $(call GEN4_KEYBOARD,Pt,pt,0000))
$(eval $(call GEN4_KEYBOARD,HGSS,hgss,0011))

define GEN4_RULES
gen4_original_$(1) := original_files/$(2)/$(1)
gen4_files_$(1) := banner.bin metadata.json md5.txt README.md $$(patsubst $$(gen4_original_$(1))/%,%,$$(wildcard $$(gen4_original_$(1))/preprocessing/*))
gen4_resources_$(1) := $$(addprefix out/$(1)/,$$(gen4_files_$(1)))
ifeq ($(1),$(3))
gen4_textures_$(2) := $$(shell "$$(PYTHON)" scripts/gen4_build.py outputs $(1))
ifneq ($$(.SHELLSTATUS),0)
$$(error Failed to read $(2) resource outputs)
endif
gen4_resources_$(1) += $$(addprefix out/$(1)/data/,$$(gen4_textures_$(2)) data/utility.bin dwc/utility.bin)
gen4_inputs_$(1) := files/utility.bin $$(shell /usr/bin/find original_files/$(2)/data) $$(shell "$$(PYTHON)" scripts/gen4_build.py inputs $(1))
ifneq ($$(.SHELLSTATUS),0)
$$(error Failed to read $(2) resource inputs)
endif
gen4_data_$(1) := out/$(1)/data/$(gen4_font_$(2)) out/$(1)/data/$(gen4_message_$(2))

ifneq ($(filter DP Pt,$(2)),)
gen4_data_$(1) += out/$(1)/data/data/eoo.dat

out/$(1)/data/data/eoo.dat: original_files/$(2)/data/data/eoo.dat out/$(1)/data/$(gen4_font_$(2)) texts/$(2)/zh_Hans/eoo.json scripts/gen4_eoo.py $$(gen4_text) $$(gen4_common)
	"$$(PYTHON)" scripts/gen4_build.py eoo $(1)
endif

ifndef GEN4_PREBUILT_FONTS
out/$(1)/data/$(gen4_font_$(2)): original_files/$(2)/data/$(gen4_font_$(2)) $$(gen4_font_inputs) files/CharTable.txt scripts/gen4_font.py scripts/font_common.py scripts/create_pinyin_table.py scripts/helper.py $$(gen4_common)
	"$$(PYTHON)" scripts/gen4_build.py archive $(1) $(gen4_font_$(2))
endif

out/$(1)/data/$(gen4_message_$(2)): original_files/$(2)/data/$(gen4_message_$(2)) temp/$(2)/messages.txt $$(gen4_text) $$(gen4_common)
	"$$(PYTHON)" scripts/gen4_build.py archive $(1) $(gen4_message_$(2))
else
gen4_inputs_$(1) := $$(filter out/$(3)/data/%,$$(gen4_resources_$(3)) $$(gen4_data_$(3)))
gen4_resources_$(1) += $$(patsubst out/$(3)/%,out/$(1)/%,$$(gen4_inputs_$(1)))
endif

$$(gen4_resources_$(1)) &: $$(gen4_inputs_$(1)) $$(addprefix $$(gen4_original_$(1))/,$$(gen4_files_$(1))) $$(gen4_common)
	"$$(PYTHON)" scripts/gen4_build.py resources $(1)

gen4_patches_$(1) := asm/$(2)/build/$(1)/patches.elf
$$(gen4_patches_$(1)): gen4-check-compile
	$$(MAKE) --no-print-directory -C asm/$(2) GAME=$(1)

gen4_overlays_$(1) := $$(notdir $$(wildcard $$(gen4_original_$(1))/overlay/overlay_*.bin))
gen4_binaries_$(1) := out/$(1)/arm9.bin out/$(1)/overarm9.bin out/$(1)/symbols.txt $$(addprefix out/$(1)/overlay/,$$(gen4_overlays_$(1)) overlay_$(if $(filter HGSS,$(2)),0011,0000).bin) $(if $(filter D Pt,$(1)),out/Aikotoba-$(2).txt)

$$(gen4_binaries_$(1)) &: $$(addprefix $$(gen4_original_$(1))/,arm9.bin overarm9.bin $$(addprefix overlay/,$$(gen4_overlays_$(1)))) $$(wildcard $$(gen4_original_$(1))/pms_aikotoba.bin) temp/$(2)/messages.txt $$(gen4_keyboard_$(if $(filter HGSS,$(2)),HGSS,$(1))) $$(gen4_patches_$(1)) scripts/gen4_binaries.py scripts/gen4_text.py $$(gen4_common)
	"$$(PYTHON)" scripts/gen4_build.py binaries $(1)

out/Patch-$(1).xzp: $$(gen4_resources_$(1)) $$(gen4_data_$(1)) $$(gen4_binaries_$(1)) $$(gen4_common)
	"$$(PYTHON)" scripts/gen4_build.py package $(1)
endef

$(foreach game,$(filter D P,$(gen4_games)),$(eval $(call GEN4_RULES,$(game),DP,D)))
$(foreach game,$(filter Pt,$(gen4_games)),$(eval $(call GEN4_RULES,$(game),Pt,Pt)))
$(foreach game,$(filter HG SS,$(gen4_games)),$(eval $(call GEN4_RULES,$(game),HGSS,HG)))
