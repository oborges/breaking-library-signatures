#!/usr/bin/env bash
# dynamic_signature.sh BINARY [INPUT]
#
# Prints the DYNAMIC library signature: the sequence of external functions the
# program actually calls at runtime, recovered with ltrace -- the closest
# open-source analogue to what LIBSIG records with Valgrind. We keep only calls
# that ORIGINATE in the program binary ("<prog>->func"), dropping libc-internal
# chatter (libc.so.6->__tunable_get_val, malloc, _dl_*, ...) and CRT plumbing.
set -uo pipefail
bin="${1:?usage: dynamic_signature.sh BINARY [INPUT]}"
in="${2:-16}"
base=$(basename "$bin")

ltrace -C -e '*' "$bin" "$in" 2>&1 \
  | grep -E "^${base}->" \
  | sed -E "s/^${base}->([A-Za-z0-9_]+).*/\1/" \
  | grep -E -v '^(__cxa_finalize|__cxa_atexit|__libc_start_main|__libc_csu_init)$' \
  | paste -sd ' ' -
