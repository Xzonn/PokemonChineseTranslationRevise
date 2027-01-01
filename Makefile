SHELL := /bin/sh
.DEFAULT_GOAL := all
.DELETE_ON_ERROR:
.NOTPARALLEL:

PYTHON ?= python

ifeq ($(origin XZ_PATCH_VERSION),undefined)
XZ_PATCH_VERSION := $(shell git rev-parse HEAD)
ifneq ($(.SHELLSTATUS),0)
$(error Failed to read Git version)
endif
endif
export XZ_PATCH_VERSION

.PHONY: all check-version check-compile
all: gen4 gen5

original = $(firstword $(wildcard original_files/$(2)/$(1)/$(3)) original_files/$(2)/$(3))
build_common := Makefile scripts/build_common.py requirements.txt
requested_games = $(if $(filter all $(1),$(or $(MAKECMDGOALS),all)),$(2),$(filter $(2),$(patsubst out/Patch-%.xzp,%,$(MAKECMDGOALS))) $(foreach game,$(2),$(if $(filter out/$(game)/% temp/$(1)/$(game)/%,$(MAKECMDGOALS)),$(game))))

define GAME_RULES
inputs_$(2) := $$(shell "$$(PYTHON)" scripts/$(1)_build.py inputs $(2))
ifneq ($$(.SHELLSTATUS),0)
$$(error Failed to read $(2) resource inputs)
endif
resources_$(2) := $$(shell "$$(PYTHON)" scripts/$(1)_build.py outputs $(2))
ifneq ($$(.SHELLSTATUS),0)
$$(error Failed to read $(2) resource outputs)
endif
original_dirs_$(2) := $$(shell /usr/bin/find original_files/$(3) -type d)

.PHONY: $(2)
$(2): out/Patch-$(2).xzp

out/$(2)/metadata.json: $(call original,$(2),$(3),metadata.json) $$($(1)_common) check-version
	"$$(PYTHON)" scripts/$(1)_build.py metadata $(2)

out/$(2)/banner.bin: $(call original,$(2),$(3),banner.bin) $$(original_dirs_$(2)) out/$(2)/metadata.json $$($(1)_common)
	"$$(PYTHON)" scripts/$(1)_build.py banner $(2)

temp/$(1)/$(2)/resources.stamp: $$(inputs_$(2)) $$($(1)_common)
	"$$(PYTHON)" scripts/$(1)_build.py resources $(2)

$$(resources_$(2)): | temp/$(1)/$(2)/resources.stamp
	"$$(PYTHON)" scripts/$(1)_build.py resources $(2)

ifeq ($$(strip $(5) $$(filter out/$(2)/data/$(4),$$(resources_$(2)))),)
ifndef $(1)_font_inputs
$(1)_font_inputs := $$(shell "$$(PYTHON)" scripts/$(1)_build.py font-inputs)
ifneq ($$(.SHELLSTATUS),0)
$$(error Failed to read $(1) font inputs)
endif
endif
out/$(2)/data/$(4): $(call original,$(2),$(3),data/$(4)) $$(original_dirs_$(2)) $$($(1)_font_inputs) files/CharTable.txt scripts/$(1)_font.py scripts/font_common.py $$($(1)_common)
	"$$(PYTHON)" scripts/$(1)_build.py archive $(2) $(4)
endif

out/Patch-$(2).xzp: temp/$(1)/$(2)/resources.stamp $$(resources_$(2)) out/$(2)/data/$(4) out/$(2)/metadata.json out/$(2)/banner.bin $$($(1)_binaries_$(2)) $$($(1)_common)
	"$$(PYTHON)" scripts/$(1)_build.py package $(2)
endef

include scripts/gen4.mk
include scripts/gen5.mk
