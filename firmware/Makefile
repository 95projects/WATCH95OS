# SPDX-License-Identifier: MPL-2.0
# Copyright (c) 2026 Quadrat

CROSS   ?= riscv64-unknown-elf-
HOSTCC  ?= gcc
CC      := $(CROSS)gcc
OBJCOPY := $(CROSS)objcopy
SIZE    := $(CROSS)size

# Basis-Befehlssatz RV32I. Erweiterungen (M, C) erst eintragen, wenn der
# Soft-Core sie wirklich kann.
ARCH    ?= rv32i
ABI     ?= ilp32

CFLAGS  := -march=$(ARCH) -mabi=$(ABI) -Os -Wall -Wextra \
           -ffreestanding -fno-builtin -fno-tree-loop-distribute-patterns \
           -fdata-sections -ffunction-sections
ASFLAGS := -march=$(ARCH) -mabi=$(ABI)
LDFLAGS := -march=$(ARCH) -mabi=$(ABI) -nostdlib -static \
           -T link.ld -Wl,--gc-sections -Wl,-Map=build/watch95os.map
# libgcc kommt nach den Objekten (Hilfsfunktionen für *, /, falls nötig).
LDLIBS  := -lgcc

LOGIK := src/uhr.c src/app.c src/ht1621.c src/proto.c
SRC   := src/main.c src/hw.c src/mem.c $(LOGIK)
OBJS  := build/start.o $(SRC:src/%.c=build/%.o)

all: build/watch95os.elf build/watch95os.bin build/watch95os.hex
	$(SIZE) build/watch95os.elf

build:
	mkdir -p build

build/%.o: src/%.S | build
	$(CC) $(ASFLAGS) -c $< -o $@

build/%.o: src/%.c $(wildcard src/*.h) | build
	$(CC) $(CFLAGS) -c $< -o $@

build/watch95os.elf: $(OBJS) link.ld
	$(CC) $(OBJS) $(LDFLAGS) $(LDLIBS) -o $@

build/watch95os.bin: build/watch95os.elf
	$(OBJCOPY) -O binary $< $@

build/watch95os.hex: build/watch95os.elf
	$(OBJCOPY) -O ihex $< $@

test: | build
	$(HOSTCC) -std=c11 -Wall -Wextra -Werror -O2 tests/test.c $(LOGIK) -o build/test
	./build/test

# Gegenstelle zum Testen: Protokoll auf stdin/stdout (tests/wirt.c)
wirt: | build
	$(HOSTCC) -std=c11 -Wall -Wextra -Werror -O2 tests/wirt.c $(LOGIK) -o build/wirt

clean:
	rm -rf build

.PHONY: all test wirt clean
