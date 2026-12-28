#!/bin/sh
set -eu
out=$(realpath "$1")
mkdir -p "$out"
scratch=$(mktemp -d)
trap 'rm -rf "$scratch"' EXIT HUP INT TERM
export PROFILE_WORK="$scratch"
export LLVM_PROFILE_FILE="$scratch/%m-%p.profraw"
clang --version > "$out/toolchain.txt"
llvm-cov --version >> "$out/toolchain.txt"

# Eylul's unit/file script uses temporary binaries. Retain instrumented
# copies so llvm-cov can read the mappings after the test script cleans up.
cat > "$scratch/profile-cc" <<'EOF'
#!/bin/sh
set -eu
clang -fprofile-instr-generate -fcoverage-mapping "$@"
output=
while [ "$#" -gt 0 ]; do
  if [ "$1" = -o ]; then
    output=$2
    break
  fi
  shift
done
case "${output##*/}" in
  account_test|file_test) cp "$output" "$PROFILE_WORK/${output##*/}" ;;
esac
EOF
chmod +x "$scratch/profile-cc"
make CC="$scratch/profile-cc" BUILD="$scratch/bin" EVIDENCE="$scratch/evidence" test
llvm-profdata merge -sparse "$scratch"/*.profraw -o "$scratch/merged"
set -- "$scratch/bin/bank" -object "$scratch/bin/enes_check" \
  -object "$scratch/bin/irem_unit" -object "$scratch/bin/irem_integration" \
  -object "$scratch/bin/eylul_logout" -object "$scratch/account_test" \
  -object "$scratch/file_test" -instr-profile="$scratch/merged" src/
llvm-cov report "$@" > "$out/summary.txt"
llvm-cov show -show-branches=count "$@" > "$out/lines.txt"
llvm-cov export "$@" > "$out/profile.json"
cat "$out/summary.txt"
