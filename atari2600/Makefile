# Makefile -- a convenience wrapper. build.sh is the real build.
#
# The root build (mekkogx) drives the C toolchains; this port is 6502
# assembly under Macroassembler AS, a different toolchain entirely, so it
# stands alone next to intv/.
#
# Test it in Stella, the Go 2600 desktop's core: MAME's TIA mis-draws the
# 36-column kernel this client draws on.

ENDPOINT ?= https://fujirkle.carr-designs.com/
FUJI_FIRMWARE ?= $(HOME)/Workspace/fujinet-firmware

SRC := $(wildcard src/*.asm src/*.inc)
TOOLS := tools/checkbanks.py tools/mktail.py tools/mkdice.py

.PHONY: all clean

all: build/fujirkle.bin

build/fujirkle.bin: $(SRC) build.sh $(TOOLS)
	ENDPOINT="$(ENDPOINT)" FUJI_FIRMWARE="$(FUJI_FIRMWARE)" ./build.sh

clean:
	rm -rf build
