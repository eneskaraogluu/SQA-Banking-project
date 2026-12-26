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

# Only the test copy of file_handler.c redirects these two filesystem calls.
$(BUILD)/eylul_file_faults.o: src/file_handler.c $(HEADERS)
	mkdir -p "$(BUILD)"
	$(CC) $(CPPFLAGS) $(CFLAGS) -Drename=ey_rename -Dunlink=ey_unlink -c $< -o "$@"

$(BUILD)/eylul_logout: $(filter-out src/file_handler.c,$(CORE)) src/main.c tests/system/eylul_backup_faults.c $(BUILD)/eylul_file_faults.o $(HEADERS)
	$(CC) $(CPPFLAGS) $(CFLAGS) $(LDFLAGS) $(filter %.c %.o,$^) -o "$@"

.PHONY: test-eylul-cli
test-eylul-cli: $(BUILD)/eylul_logout
	$(PYTHON) tests/system/eylul_cli_save_test.py "$<"

test: test-enes test-eylul test-eylul-cli test-irem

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
