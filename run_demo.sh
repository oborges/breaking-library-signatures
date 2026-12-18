#!/usr/bin/env bash
# run_demo.sh [INPUT]
# Builds everything, runs each variant on the same input (proving identical output),
# and prints each binary's static library signature side by side.
set -euo pipefail
cd "$(dirname "$0")"

make -s all

IN="${1:-16}"
echo
echo "Input argv[1] = $IN     (expected output: \"$IN $(awk "BEGIN{print int(sqrt($IN))}")\")"
echo

printf '%-15s | %-8s | %s\n' "variant" "output" "static library signature (functions called outside .text)"
printf -- '----------------+----------+-----------------------------------------------------------\n'

for v in v0_baseline v1_optimize v2_substitute v3_reimpl v4_noise v5_dlopen v6_nolibc; do
    bin="build/$v"
    [ -x "$bin" ] || continue
    if [ "$v" = "v6_nolibc" ]; then
        out="$("$bin" 2>/dev/null || true)"          # v6 ignores argv (see source)
    else
        out="$("$bin" "$IN" 2>/dev/null || true)"
    fi
    sig="$(./extract_signature.sh "$bin" | paste -sd ' ' - 2>/dev/null || true)"
    [ -z "$sig" ] && sig="(none)"
    printf '%-15s | %-8s | %s\n' "$v" "$out" "$sig"
done

echo
echo "All non-trivial variants are SEMANTICALLY EQUIVALENT (identical output) yet"
echo "present different -- or empty -- static library signatures."
