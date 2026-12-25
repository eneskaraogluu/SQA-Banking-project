CC ?= cc
BUILD ?= build
CFLAGS = -std=c17 -D_POSIX_C_SOURCE=200809L -Wall -Wextra -Wpedantic -Werror -Iinclude
ifeq ($(shell uname -s),Darwin)
CFLAGS += -D_DARWIN_C_SOURCE -include xlocale.h
endif

CORE = src/validation.c src/session.c src/account.c src/file_handler.c src/transaction.c
HEADERS = $(wildcard include/*.h)

.PHONY: all build test-enes clean
all: build
build: $(BUILD)/bank

$(BUILD)/bank: $(CORE) src/main.c $(HEADERS)
	mkdir -p "$(BUILD)"
	$(CC) $(CPPFLAGS) $(CFLAGS) $(LDFLAGS) $(CORE) src/main.c -o "$@"

$(BUILD)/enes_check: src/validation.c src/session.c tests/unit/enes_validation_session_test.c $(HEADERS)
	mkdir -p "$(BUILD)"
	$(CC) $(CPPFLAGS) $(CFLAGS) $(LDFLAGS) $(filter %.c,$^) -o "$@"

test-enes: $(BUILD)/enes_check
	"$(BUILD)/enes_check"

clean:
	rm -rf "$(BUILD)"
