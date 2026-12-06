SHELL := /bin/sh
.DEFAULT_GOAL := all
.DELETE_ON_ERROR:
.NOTPARALLEL:

PYTHON ?= python

.PHONY: all
all: gen5

include scripts/gen5.mk
