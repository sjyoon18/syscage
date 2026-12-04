CC = cc
CPPFLAGS = -D_GNU_SOURCE -Iinclude
CFLAGS = -std=c11 -Wall -Wextra -Wpedantic -g

syscage: src/main.c src/sandbox.c include/sandbox.h
	$(CC) $(CPPFLAGS) $(CFLAGS) -Iinclude src/main.c src/sandbox.c -o syscage

.PHONY: clean

clean:
	rm -f syscage
