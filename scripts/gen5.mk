gen5_games := $(sort $(filter B W B2 W2,$(MAKECMDGOALS)) $(if $(filter BW,$(MAKECMDGOALS)),B W) $(if $(filter B2W2,$(MAKECMDGOALS)),B2 W2) $(patsubst out/Patch-%.xzp,%,$(filter out/Patch-%.xzp,$(MAKECMDGOALS))) $(foreach gen5_game,B W B2 W2,$(if $(filter out/$(gen5_game)/% temp/gen5/$(gen5_game)/%,$(MAKECMDGOALS)),$(gen5_game))))
ifeq ($(strip $(MAKECMDGOALS)),)
gen5_games := B W B2 W2
endif
ifneq ($(filter all gen5,$(MAKECMDGOALS)),)
gen5_games := B W B2 W2
endif

gen5_common := scripts/gen5_build.py scripts/gen5_common.py scripts/gen5_download.py requirements.txt scripts/gen5.mk
gen5_original = $(firstword $(wildcard original_files/$(2)/$(1)/$(3)) original_files/$(2)/$(3))
gen5_overlays_BW := 0010 0021 0070 0088 0094 0097 0107 0110 0119 0122 0123 0131 0135 0170 0171 0186 0194 0195 0208 0210
gen5_overlays_B2W2 := 0012 0036 0142 0168 0171 0181 0185 0194 0198 0199 0207 0214 0255 0256 0271 0280 0284 0298 0300 0324
gen5_kana_BW := a/1/1/9
gen5_kana_B2W2 := a/1/2/0

ifneq ($(strip $(gen5_games)),)
ifeq ($(origin XZ_PATCH_VERSION),undefined)
XZ_PATCH_VERSION := $(shell git rev-parse HEAD)
ifneq ($(.SHELLSTATUS),0)
$(error Failed to read Git version)
endif
endif
export XZ_PATCH_VERSION

ifndef GEN5_PREBUILT_FONTS
gen5_font_inputs := $(shell "$(PYTHON)" scripts/gen5_build.py font-inputs B)
ifneq ($(.SHELLSTATUS),0)
$(error Failed to read font inputs)
endif
endif
endif

.PHONY: gen5 BW B2W2 B W B2 W2 gen5-check-version gen5-check-compile
gen5: BW B2W2
BW: out/Patch-B.xzp out/Patch-W.xzp
B2W2: out/Patch-B2.xzp out/Patch-W2.xzp
B W B2 W2: %: out/Patch-%.xzp

define GEN5_RULES
gen5_resource_inputs_$(1) := $$(shell "$$(PYTHON)" scripts/gen5_build.py inputs $(1))
ifneq ($$(.SHELLSTATUS),0)
$$(error Failed to read $(1) resource inputs)
endif
gen5_resources_$(1) := $$(shell "$$(PYTHON)" scripts/gen5_build.py outputs $(1))
ifneq ($$(.SHELLSTATUS),0)
$$(error Failed to read $(1) resource outputs)
endif
gen5_original_dirs_$(1) := $$(shell /usr/bin/find original_files/$(2) -type d)
gen5_data_$(1) := $$(addprefix asm/$(2)/pinyin/build/$(1)/,pinyin_table.data hiragana.data katakana.data $(if $(filter BW,$(2)),items.data))
gen5_compiled_$(1) := $$(addprefix asm/$(2)/pinyin/build/$(1)/,module.bin module.sym module.elf patches.elf)
gen5_download_$(1) := $$(addprefix asm/download_play/build/$(1)/,module.bin module.sym module.elf)
gen5_binaries_$(1) := out/$(1)/arm9.bin out/$(1)/overarm9.bin $$(addprefix out/$(1)/overlay/overlay_,$$(addsuffix .bin,$$(gen5_overlays_$(2)))) $$(addprefix out/$(1)/data/dl_rom/,child_r.srl child2_r.srl station.srl demomenu)
ifeq ($(2),BW)
gen5_binaries_$(1) += $$(addprefix out/$(1)/overlay/overlay_,0237.bin 0238.bin 0239.bin) out/$(1)/data/dl_rom/receiver.dat $$(addprefix out/$(1)/data/dl_rom/link,$$(addsuffix .narc,00 01 02 03 04 05 06 07 08 09 10 11 12 13 14))
gen5_link_$(1) := asm/BW/memory_link/build/$(1)/application.elf
$$(gen5_link_$(1)) &: gen5-check-compile
	$$(MAKE) --no-print-directory -C asm/BW/memory_link GAME=$(1)
$$(gen5_binaries_$(1)): $$(gen5_link_$(1)) scripts/gen5_memory_link.py scripts/gen5_receiver.py $$(wildcard asm/BW/memory_link/*.json original_files/BW/receiver/*.bin) original_files/B2W2/data/dl_rom/child2_r.srl texts/B2W2/messages_common_list.txt texts/B2W2/zh_Hans/messages_common/0076.json texts/B2W2/zh_Hans/messages_common/0090.json texts/BW/zh_Hans/messages_common/net_err.json texts/BW/zh_Hans/messages_common/backup_err.json
endif

out/$(1)/metadata.json: $(call gen5_original,$(1),$(2),metadata.json) $$(gen5_common) gen5-check-version
	"$$(PYTHON)" scripts/gen5_build.py metadata $(1)

temp/gen5/$(1)/resources.stamp: $$(gen5_resource_inputs_$(1)) $$(gen5_common)
	"$$(PYTHON)" scripts/gen5_build.py resources $(1)

$$(gen5_resources_$(1)): | temp/gen5/$(1)/resources.stamp
	"$$(PYTHON)" scripts/gen5_build.py resources $(1)

ifndef GEN5_PREBUILT_FONTS
out/$(1)/data/a/0/2/3: $(call gen5_original,$(1),$(2),data/a/0/2/3) $$(gen5_original_dirs_$(1)) $$(gen5_font_inputs) files/CharTable.txt files/fonts/Zfull-GB.ttf scripts/gen5_font.py scripts/helper.py $$(gen5_common)
	"$$(PYTHON)" scripts/gen5_build.py archive $(1) a/0/2/3
endif

out/$(1)/banner.bin: $(call gen5_original,$(1),$(2),banner.bin) $$(gen5_original_dirs_$(1)) out/$(1)/metadata.json $$(gen5_common)
	"$$(PYTHON)" scripts/gen5_build.py banner $(1)

temp/gen5/$(1)/pinyin-data.stamp: out/$(1)/data/a/0/2/3 $(call gen5_original,$(1),$(2),data/$(gen5_kana_$(2))) $$(gen5_original_dirs_$(1)) files/pinyin.txt $(if $(filter BW,$(2)),out/$(1)/data/a/0/0/2 scripts/gen5_sort.py scripts/gen5_text.py) scripts/gen5_pinyin.py scripts/create_pinyin_table.py scripts/helper.py $$(gen5_common)
	"$$(PYTHON)" scripts/gen5_build.py pinyin-data $(1)

$$(gen5_data_$(1)): | temp/gen5/$(1)/pinyin-data.stamp
	"$$(PYTHON)" scripts/gen5_build.py pinyin-data $(1)

$$(gen5_compiled_$(1)) &: gen5-check-compile | $$(gen5_data_$(1))
	$$(MAKE) --no-print-directory -C asm/$(2)/pinyin GAME=$(1)

$$(gen5_download_$(1)) &: gen5-check-compile
	$$(MAKE) --no-print-directory -C asm/download_play GAME=$(1)

$$(gen5_binaries_$(1)): files/CharTable.txt scripts/create_pinyin_table.py scripts/helper.py
$$(gen5_binaries_$(1)) &: $(call gen5_original,$(1),$(2),arm9.bin) $(call gen5_original,$(1),$(2),overarm9.bin) $(foreach index,$(gen5_overlays_$(2)),$(call gen5_original,$(1),$(2),overlay/overlay_$(index).bin)) $(foreach name,child_r.srl child2_r.srl,$(call gen5_original,$(1),$(2),data/dl_rom/$(name))) original_files/station/ds_demo_client.srl asm/download_play/child.S asm/download_play/Makefile out/$(1)/data/a/0/0/2 out/$(1)/data/a/0/2/3 $$(gen5_original_dirs_$(1)) files/$(2)/sort.json scripts/gen5_pinyin.py scripts/gen5_sort.py $$(gen5_compiled_$(1)) $$(gen5_download_$(1)) $$(gen5_common)
	"$$(PYTHON)" scripts/gen5_build.py binaries $(1)

out/Patch-$(1).xzp: temp/gen5/$(1)/resources.stamp $$(gen5_resources_$(1)) out/$(1)/data/a/0/2/3 out/$(1)/metadata.json out/$(1)/banner.bin $$(gen5_binaries_$(1)) scripts/gen5.mk
	"$$(PYTHON)" scripts/gen5_build.py package $(1)
endef

$(foreach gen5_game,$(gen5_games),$(eval $(call GEN5_RULES,$(gen5_game),$(if $(filter B W,$(gen5_game)),BW,B2W2))))
