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

test: build/test-config
	./build/test-config

check-config: build/yorb-config-check
	./build/yorb-config-check examples/yorb.cfg

clean:
	rm -rf build
