CC ?= cc
CFLAGS ?= -std=c11 -Wall -Wextra -Werror -O2
CPPFLAGS += -Iinclude

.PHONY: all test test-ext2 clean check-config
all: build/yorb-config-check

build:
	mkdir -p build

build/yorb-config-check: src/config.c src/config_check.c include/yorb_config.h | build
	$(CC) $(CPPFLAGS) $(CFLAGS) src/config.c src/config_check.c -o $@

build/test-config: src/config.c tests/test_config.c include/yorb_config.h | build
	$(CC) $(CPPFLAGS) $(CFLAGS) src/config.c tests/test_config.c -o $@

test: build/test-config
	./build/test-config

check-config: build/yorb-config-check
	./build/yorb-config-check examples/yorb.cfg

clean:
	rm -rf build

# BIOS/MBR bootstrap artifacts (requires NASM).
NASM ?= nasm

.PHONY: bios-stage
bios-stage: build/yorb-mbr.bin build/yorb-stage2.bin build/yorb-bios-bootstrap.bin

build/yorb-mbr.bin: boot/bios/mbr.asm | build
	$(NASM) -f bin $< -o $@
	test "$$(wc -c < $@)" -eq 512

build/yorb-stage2.bin: boot/bios/stage2.asm | build
	$(NASM) -f bin $< -o $@
	test "$$(wc -c < $@)" -eq 16384

build/yorb-bios-bootstrap.bin: build/yorb-mbr.bin build/yorb-stage2.bin
	cat $^ > $@
