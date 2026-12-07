CC = cc
CPPFLAGS = -D_GNU_SOURCE -Iinclude
CFLAGS = -std=c11 -Wall -Wextra -Wpedantic -g

syscage: src/main.c src/sandbox.c include/sandbox.h
	$(CC) $(CPPFLAGS) $(CFLAGS) -Iinclude src/main.c src/sandbox.c -o syscage

memory_probe: tests/helpers/memory_probe.c
	$(CC) $(CPPFLAGS) $(CFLAGS) tests/helpers/memory_probe.c -o memory_probe

.PHONY: clean test

clean:
	rm -f syscage memory_probe

test: syscage memory_probe
	python3 tests/integration/test_syscage.py