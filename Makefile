CC ?= cc
CFLAGS ?= -std=c11 -Wall -Wextra -Werror -O2
CPPFLAGS += -Iinclude

.PHONY: all test clean check-config
all: build/yorb-config-check

build:
	mkdir -p build

build/yorb-config-check: src/config.c src/config_check.c include/yorb_config.h | build
	$(CC) $(CPPFLAGS) $(CFLAGS) src/config.c src/config_check.c -o $@

build/test-config: src/config.c tests/test_config.c include/yorb_config.h | build
	$(CC) $(CPPFLAGS) $(CFLAGS) src/config.c tests/test_config.c -o $@

build/test-ext2: src/ext2.c tests/test_ext2.c include/yorb_ext2.h | build
	$(CC) $(CPPFLAGS) $(CFLAGS) src/ext2.c tests/test_ext2.c -o $@

build/test-elf: src/elf.c tests/test_elf.c include/yorb_elf.h | build
	$(CC) $(CPPFLAGS) $(CFLAGS) src/elf.c tests/test_elf.c -o $@

build/test-bootinfo: tests/test_bootinfo.c include/yorb_bootinfo.h | build
	$(CC) $(CPPFLAGS) $(CFLAGS) tests/test_bootinfo.c -o $@

build/test-multiboot2: src/multiboot2.c tests/test_multiboot2.c include/yorb_multiboot2.h | build
	$(CC) $(CPPFLAGS) $(CFLAGS) src/multiboot2.c tests/test_multiboot2.c -o $@

build/test-bootflow: src/config.c src/ext2.c src/elf.c src/bootflow.c tests/test_bootflow.c include/yorb_bootflow.h | build
	$(CC) $(CPPFLAGS) $(CFLAGS) src/config.c src/ext2.c src/elf.c src/bootflow.c tests/test_bootflow.c -o $@

test: build/test-config build/test-ext2 build/test-elf build/test-bootinfo build/test-bootflow build/test-multiboot2
	./build/test-config
	./build/test-ext2
	./build/test-elf
	./build/test-bootinfo
	./build/test-bootflow
	./build/test-multiboot2
	python3 tests/test_patch_mbr.py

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

.PHONY: patch-mbr
patch-mbr: bios-stage
	@test -n "$(IMAGE)" || (echo "Usage: make patch-mbr IMAGE=path/to/disk.img" >&2; exit 2)
	python3 tools/patch_mbr.py --image "$(IMAGE)" --mbr build/yorb-mbr.bin
