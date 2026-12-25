#!/bin/sh
set -eu
cd "$(dirname "$0")/.."
if [ "$#" -eq 0 ]; then
  exec make test-irem
fi
build=$1
evidence=$2
"$build/irem_unit"
"$build/irem_integration"
python3 tests/system/irem_cli_test.py "$build/bank" "$evidence"
