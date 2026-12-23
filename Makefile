CC ?= cc
CFLAGS = -std=c17 -D_POSIX_C_SOURCE=200809L -Wall -Wextra -Wpedantic -Werror -Iinclude

.PHONY: test-enes clean

test-enes: build/enes_check
	./build/enes_check

build/enes_check: src/validation.c src/session.c tests/unit/enes_validation_session_test.c $(wildcard include/*.h)
	mkdir -p build
	$(CC) $(CFLAGS) src/validation.c src/session.c tests/unit/enes_validation_session_test.c -o $@

clean:
	rm -rf build
