CC ?= cc
CFLAGS = -std=c99 -Wall -Wextra -Werror -O0 -g \
         -I. -I../../firmware/Core/Inc

TESTS = test_smoke test_ring_buffer test_ascii_to_hid test_cmd_parser test_hid_layout

# Each test produces a binary. Sources are listed below; subsequent tasks
# add their own modules to the dependency lists.

all: $(TESTS:%=build/%)

build:
	@mkdir -p build

build/test_smoke: test_smoke.c test_framework.h | build
	$(CC) $(CFLAGS) test_smoke.c -o $@

build/test_ring_buffer: test_ring_buffer.c test_framework.h \
                       ../../firmware/Core/Inc/ring_buffer.h \
                       ../../firmware/Core/Src/ring_buffer.c | build
	$(CC) $(CFLAGS) test_ring_buffer.c ../../firmware/Core/Src/ring_buffer.c -o $@

build/test_ascii_to_hid: test_ascii_to_hid.c test_framework.h \
                        ../../firmware/Core/Inc/ascii_to_hid.h \
                        ../../firmware/Core/Src/ascii_to_hid.c | build
	$(CC) $(CFLAGS) test_ascii_to_hid.c ../../firmware/Core/Src/ascii_to_hid.c -o $@

build/test_cmd_parser: test_cmd_parser.c test_framework.h \
                      ../../firmware/Core/Inc/cmd_parser.h \
                      ../../firmware/Core/Inc/hid_modifiers.h \
                      ../../firmware/Core/Src/cmd_parser.c | build
	$(CC) $(CFLAGS) test_cmd_parser.c ../../firmware/Core/Src/cmd_parser.c -o $@

build/test_hid_layout: test_hid_layout.c test_framework.h \
                      ../../firmware/Core/Inc/hid_layout.h \
                      ../../firmware/Core/Inc/ascii_to_hid.h \
                      ../../firmware/Core/Inc/hid_modifiers.h \
                      ../../firmware/Core/Src/hid_layout.c \
                      ../../firmware/Core/Src/ascii_to_hid.c | build
	$(CC) $(CFLAGS) test_hid_layout.c \
	    ../../firmware/Core/Src/hid_layout.c \
	    ../../firmware/Core/Src/ascii_to_hid.c -o $@

test: $(TESTS:%=build/%)
	@set -e; for t in $(TESTS); do \
	  echo "==> $$t"; \
	  ./build/$$t; \
	done
	@echo "--"; echo "All host tests passed."

clean:
	rm -rf build
.PHONY: all test clean
