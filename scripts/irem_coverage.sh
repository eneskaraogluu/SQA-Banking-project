#!/bin/sh
set -eu
cd "$(dirname "$0")/.."
mkdir -p "$1"
out=$(CDPATH= cd -- "$1" && pwd)
scratch=$(mktemp -d)
trap 'rm -rf "$scratch"' EXIT HUP INT TERM
export LLVM_PROFILE_FILE="$scratch/%m.profraw"
flags="-fprofile-instr-generate -fcoverage-mapping"
make CC=clang BUILD="$scratch/bin" EVIDENCE="$out" CPPFLAGS="$flags" LDFLAGS="$flags" test-irem
llvm_tool() {
  if [ "$(uname -s)" = Darwin ]; then
    xcrun "$@"
  else
    command "$@"
  fi
}
llvm_tool llvm-profdata merge -sparse "$scratch"/*.profraw -o "$scratch/merged"
set -- "$scratch/bin/bank" -object "$scratch/bin/irem_unit" \
  -object "$scratch/bin/irem_integration" -instr-profile="$scratch/merged" 'src/'
llvm_tool llvm-cov report "$@" > "$out/summary.txt"
llvm_tool llvm-cov show -show-branches=count "$@" > "$out/lines.txt"
llvm_tool llvm-cov export "$@" > "$out/profile.json"
cat "$out/summary.txt"
