#!/bin/sh
set -eu

root=$(CDPATH= cd -- "$(dirname -- "$0")/.." && pwd)
scratch=$(mktemp -d "${TMPDIR:-/tmp}/eylul-tests.XXXXXX")
trap 'rm -rf "$scratch"' EXIT HUP INT TERM
cc=${CC:-cc}

printf 'Eylul tests: C17, -Wall -Wextra -Wpedantic -Werror\n'
"$cc" -std=c17 -D_POSIX_C_SOURCE=200809L -Wall -Wextra -Wpedantic -Werror \
  -I"$root/include" "$root/src/validation.c" "$root/src/account.c" \
  "$root/tests/unit/eylul_account_test.c" -o "$scratch/account_test"
"$cc" -std=c17 -D_POSIX_C_SOURCE=200809L -Wall -Wextra -Wpedantic -Werror \
  -I"$root/include" "$root/src/validation.c" "$root/src/account.c" \
  "$root/src/file_handler.c" "$root/tests/integration/eylul_file_test.c" \
  -o "$scratch/file_test"
printf 'COMPILED: both Eylul test binaries\n'

failed=0
"$scratch/account_test" || failed=1
"$scratch/file_test" || failed=1
if [ "$failed" -ne 0 ]; then
  printf 'FAIL: Eylul tests\n' >&2
  exit 1
fi
printf 'PASS: all Eylul account and file integration tests\n'
