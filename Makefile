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

.PHONY: all
all: gen4 gen5

include scripts/gen4.mk
include scripts/gen5.mk
