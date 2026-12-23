# SPDX-License-Identifier: MPL-2.0
# Copyright (c) 2026 Quadrat

FW     ?= ../firmware
CPU    := ../Lizenzen/picorv32/picorv32.v
VQUELLEN := rtl/soc.v rtl/uart.v sim/tb.v

sim: build/sim.vvp build/firmware.hex
	vvp build/sim.vvp

build:
	mkdir -p build

$(CPU): tools/hole_picorv32.sh
	sh tools/hole_picorv32.sh

firmware:
	$(MAKE) -C $(FW)

build/firmware.hex: firmware tools/bin2hex.py | build
	python3 tools/bin2hex.py $(FW)/build/watch95os.bin $@

build/sim.vvp: $(VQUELLEN) $(CPU) | build
	iverilog -g2012 -o $@ $(VQUELLEN) $(CPU)

clean:
	rm -rf build

.PHONY: sim firmware clean
