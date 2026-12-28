#!/bin/sh
set -eu
scratch=$(mktemp -d)
trap 'rm -rf "$scratch"' EXIT HUP INT TERM
cat > "$scratch/cc" <<'EOF'
#!/bin/sh
exec gcc -fsanitize=address,undefined -fno-omit-frame-pointer -fno-pie -no-pie "$@"
EOF
chmod +x "$scratch/cc"
export ASAN_OPTIONS=detect_leaks=1:halt_on_error=1
export UBSAN_OPTIONS=halt_on_error=1
make CC="$scratch/cc" BUILD="$scratch/bin" EVIDENCE="$scratch/evidence" test
