gen4_games := $(call requested_games,gen4,D P Pt HG SS) $(if $(filter DP,$(MAKECMDGOALS)),D P) $(if $(filter HGSS,$(MAKECMDGOALS)),HG SS)
gen4_games := $(sort $(gen4_games) $(if $(filter P,$(gen4_games)),D) $(if $(filter SS,$(gen4_games)),HG) $(if $(filter out/Aikotoba-DP.txt,$(MAKECMDGOALS)),D) $(if $(filter out/Aikotoba-Pt.txt,$(MAKECMDGOALS)),Pt))

gen4_common := $(build_common) scripts/gen4_build.py scripts/gen4.mk
gen4_transfer := asm/poketransfer/Makefile $(wildcard asm/poketransfer/*.ld asm/poketransfer/*.json asm/poketransfer/include/* asm/poketransfer/source/* scripts/build_transfer_*.py scripts/create_transfer_*.py) scripts/transfer_menu_profiles.py scripts/gen5_text.py texts/poketransfer/zh_Hans/client.txt texts/poketransfer/zh_Hans/receiver.txt texts/DP/zh_Hans/monsname.json $(wildcard original_files/poketransfer/client/* original_files/poketransfer/receiver/*)
gen4_font_DP := graphic/font.narc
gen4_font_Pt := graphic/pl_font.narc
gen4_font_HGSS := a/0/1/6
gen4_message_DP := msgdata/msg.narc
gen4_message_Pt := msgdata/pl_msg.narc
gen4_message_HGSS := a/0/2/7

.PHONY: gen4 DP HGSS
gen4: DP Pt HGSS
DP: D P
HGSS: HG SS

define GEN4_KEYBOARD
gen4_keyboard_$(1) := $$(addprefix asm/pinyin_keyboard/build/$(2)_overlay_,$(3).elf $(3).bin ldr.elf ldr.bin)
$$(gen4_keyboard_$(1)) &: check-compile
	$$(MAKE) --no-print-directory -C asm/pinyin_keyboard GAME=$(1)
endef

$(eval $(call GEN4_KEYBOARD,D,D,0000))
$(eval $(call GEN4_KEYBOARD,P,P,0000))
$(eval $(call GEN4_KEYBOARD,Pt,pt,0000))
$(eval $(call GEN4_KEYBOARD,HGSS,hgss,0011))

define GEN4_RULES
gen4_original_$(1) := original_files/$(2)/$(1)
gen4_patches_$(1) := asm/$(2)/build/$(1)/patches.elf
gen4_overlays_$(1) := $$(notdir $$(wildcard $$(gen4_original_$(1))/overlay/overlay_*.bin))
gen4_binaries_$(1) := out/$(1)/arm9.bin out/$(1)/overarm9.bin out/$(1)/symbols.txt $$(addprefix out/$(1)/overlay/,$$(gen4_overlays_$(1)) overlay_$(if $(filter HGSS,$(2)),0011,0000).bin) $(if $(filter D Pt,$(1)),out/Aikotoba-$(2).txt)

$(call GAME_RULES,gen4,$(1),$(2),$(gen4_font_$(2)),$(GEN4_PREBUILT_FONTS))

out/Patch-$(1).xzp: $$(gen4_transfer) original_files/poketransfer/$(1)/arm7.bin

ifneq ($(filter D Pt,$(1)),)
out/Patch-$(1).xzp: out/$(1)/data/data/eoo.dat
out/$(1)/data/data/eoo.dat: original_files/$(2)/data/data/eoo.dat out/$(1)/data/$(gen4_font_$(2)) texts/$(2)/zh_Hans/eoo.json scripts/gen4_eoo.py scripts/gen4_text.py scripts/create_pinyin_table.py files/CharTable.txt $$(gen4_common)
	"$$(PYTHON)" scripts/gen4_build.py eoo $(1)
endif

$$(gen4_patches_$(1)): check-compile $$(gen4_keyboard_$(if $(filter HGSS,$(2)),HGSS,$(1)))
	$$(MAKE) --no-print-directory -C asm/$(2) GAME=$(1)

$$(gen4_binaries_$(1)) &: $$(addprefix $$(gen4_original_$(1))/,arm9.bin overarm9.bin $$(addprefix overlay/,$$(gen4_overlays_$(1)))) $$(wildcard $$(gen4_original_$(1))/pms_aikotoba.bin) out/$(1)/data/$(gen4_message_$(2)) $$(gen4_keyboard_$(if $(filter HGSS,$(2)),HGSS,$(1))) $$(gen4_patches_$(1)) scripts/gen4_binaries.py $$(gen4_common)
	"$$(PYTHON)" scripts/gen4_build.py binaries $(1)
endef

$(foreach game,$(filter D P,$(gen4_games)),$(eval $(call GEN4_RULES,$(game),DP)))
$(foreach game,$(filter Pt,$(gen4_games)),$(eval $(call GEN4_RULES,$(game),Pt)))
$(foreach game,$(filter HG SS,$(gen4_games)),$(eval $(call GEN4_RULES,$(game),HGSS)))
