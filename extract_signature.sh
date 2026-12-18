#!/usr/bin/env bash
# extract_signature.sh BINARY
#
# Prints the STATIC library signature of BINARY: the external functions it must
# resolve outside its own .text section (undefined + weak-undefined symbols). For
# a dynamically-linked binary these are exactly the "calls to functions outside
# .text", recovered statically, as a static classifier would.
#
# The DYNAMIC view (what actually gets called at runtime, which is what LIBSIG
# records) is produced by dynamic_signature.sh via ltrace.
set -uo pipefail
bin="${1:?usage: extract_signature.sh BINARY}"

# C-runtime / loader / fortify plumbing -- not part of the program's own library
# usage. Filtered so the variants are comparable across platforms.
filter='dyld_stub_binder|stack_chk|__cxa|_ITM_|gmon_start|tunable|^_dl_|_DYNAMIC|GLOBAL_OFFSET|^abort$|^stdout$|^stderr$|^stdin$|stdoutp|stderrp|stdinp|Unwind_Resume|register_frame|libc_start|libc_csu|__assert'

# nm -u lists undefined (U) and weak-undefined (w/v) symbols. Take the symbol name
# (last field); drop a leading underscore (macOS ABI prefix) and any @VERSION
# suffix (Linux versioned symbols).
if [ "$(uname)" = "Darwin" ]; then
    names=$(nm -u "$bin" 2>/dev/null | awk '{print $NF}' | sed -E 's/^_//')
else
    names=$(nm -u "$bin" 2>/dev/null | awk '{print $NF}' | sed -E 's/@.*$//')
fi

printf '%s\n' "$names" \
  | grep -E -v "$filter" \
  | grep -E -v '^[[:space:]]*$' \
  | sort -u
