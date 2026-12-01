CC = gcc
CFLAGS = -std=c99 -Wall -Wextra -Werror -pedantic

.PHONY: test clean

test: build/test_logic
	./build/test_logic

build/test_logic: src/safe_logic.c tests/test_logic.c include/safe_logic.h include/safe_config.h
	mkdir -p build
	$(CC) $(CFLAGS) -Iinclude src/safe_logic.c tests/test_logic.c -o $@

clean:
	rm -rf build
