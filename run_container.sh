#!/usr/bin/env bash
# Entry point run inside the Linux container: builds everything, then prints the
# STATIC and DYNAMIC library signatures of every variant side by side, and ends
# with the three-way static/ltrace/loader view of the dlopen variant.
set -uo pipefail
cd "$(dirname "$0")"
IN="${1:-16}"

echo "=========== STATIC signatures (nm -u) ==========="
./run_demo.sh "$IN"

echo
echo "=========== DYNAMIC signatures (ltrace) ==========="
printf '%-15s | %s\n' "variant" "dynamic library signature (calls ltrace records leaving the program)"
printf -- '----------------+---------------------------------------------------------------------\n'
for v in v0_baseline v1_optimize v2_substitute v3_reimpl v4_noise v5_dlopen v6_nolibc; do
    [ -x "build/$v" ] || continue
    if [ "$v" = v6_nolibc ]; then
        sig="(no library calls -- freestanding, raw syscalls only)"
    else
        sig=$(./dynamic_signature.sh "build/$v" "$IN")
        [ -z "$sig" ] && sig="(none captured)"
    fi
    printf '%-15s | %s\n' "$v" "$sig"
done

echo
echo "=========== v5_dlopen: static vs ltrace vs loader ==========="
echo "nm     (static recovery) : $(./extract_signature.sh build/v5_dlopen | paste -sd ' ' -)"
echo "ltrace (PLT-based trace) : $(./dynamic_signature.sh build/v5_dlopen "$IN")"
printf 'ld.so  (runtime resolve) : '
LD_DEBUG=symbols ./build/v5_dlopen "$IN" 2>&1 | sed -nE 's/.*symbol=(atoi|sqrt|printf);.*/\1/p' | paste -sd ' ' -

cat <<'EOF'

INTERPRETATION
 - nm AND ltrace both MISS atoi/sqrt/printf: dlopen+dlsym hides the real calls
   from static recovery AND from PLT-based dynamic tracers (ltrace, RTLD-AUDIT).
 - Yet the program prints "16 4", and the dynamic linker resolves all three
   functions at runtime (the line above). The calls really do cross .text.
 - Only a tracer that watches the actual .text-boundary jumps -- the Valgrind-
   based LIBSIG, or symbol-level breakpoints -- recovers them. This is exactly
   why the paper builds LIBSIG on Valgrind and reports that ltrace/RTLD-AUDIT
   fail in cases where the Valgrind version succeeds (Sections III-B, V-B).
 - v6_nolibc is the only variant with a truly EMPTY signature at every level:
   freestanding, static, raw syscalls, no .text-boundary crossing at all.
EOF
