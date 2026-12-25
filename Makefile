CC ?= cc
PYTHON ?= python3
BUILD ?= build
EVIDENCE ?= $(BUILD)/evidence
CFLAGS = -std=c17 -D_POSIX_C_SOURCE=200809L -Wall -Wextra -Wpedantic -Werror -Iinclude
ifeq ($(shell uname -s),Darwin)
CFLAGS += -D_DARWIN_C_SOURCE -include xlocale.h
endif

CORE = src/validation.c src/session.c src/account.c src/file_handler.c src/transaction.c
HEADERS = $(wildcard include/*.h)

.PHONY: all build test test-enes test-eylul test-irem mutation regression verify clean
all: build
build: $(BUILD)/bank

$(BUILD)/bank: $(CORE) src/main.c $(HEADERS)
	mkdir -p "$(BUILD)"
	$(CC) $(CPPFLAGS) $(CFLAGS) $(LDFLAGS) $(CORE) src/main.c -o "$@"

$(BUILD)/enes_check: src/validation.c src/session.c tests/unit/enes_validation_session_test.c $(HEADERS)
	mkdir -p "$(BUILD)"
	$(CC) $(CPPFLAGS) $(CFLAGS) $(LDFLAGS) $(filter %.c,$^) -o "$@"

$(BUILD)/irem_unit: $(CORE) tests/unit/irem_transaction_test.c $(HEADERS)
	mkdir -p "$(BUILD)"
	$(CC) $(CPPFLAGS) $(CFLAGS) $(LDFLAGS) $(filter %.c,$^) -o "$@"

$(BUILD)/irem_integration: $(CORE) tests/integration/irem_transaction_integration_test.c $(HEADERS)
	mkdir -p "$(BUILD)"
	$(CC) $(CPPFLAGS) $(CFLAGS) $(LDFLAGS) $(filter %.c,$^) -o "$@"

test-enes: $(BUILD)/enes_check
	"$(BUILD)/enes_check"

test-eylul:
	TEAM_CC="$(CC)" CC="$(CURDIR)/scripts/irem_eylul_cc.sh" sh scripts/test_eylul.sh

test-irem: $(BUILD)/bank $(BUILD)/irem_unit $(BUILD)/irem_integration
	sh scripts/test_irem.sh "$(BUILD)" "$(EVIDENCE)/system"

test: test-enes test-eylul test-irem

mutation: test-irem
	$(PYTHON) scripts/irem_experiments.py mutation "$(EVIDENCE)/mutation" --cc "$(CC)"

regression: build
	$(PYTHON) scripts/irem_experiments.py regression "$(EVIDENCE)/regression" --cc "$(CC)"

verify: test mutation regression

clean:
	rm -rf "$(BUILD)"

.PHONY: coverage
coverage:
	sh scripts/irem_coverage.sh "$(EVIDENCE)/coverage"
