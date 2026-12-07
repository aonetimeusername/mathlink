#!/bin/sh
# Host-side tests of the calculator UI logic: no calculator and no fxSDK compiler needed,
# only a C compiler (Apple Command Line Tools) and gint's header gint/keycodes.h.
#   GINT_INCLUDE=/path/to/gint/include ./tests/run_tests.sh
# The display/USB/keyboard parts of gint are replaced by stubs in tests/stubs/.
set -e
cd "$(dirname "$0")"
if [ -z "$GINT_INCLUDE" ] || [ ! -f "$GINT_INCLUDE/gint/keycodes.h" ]; then
  echo "Set GINT_INCLUDE to the folder that contains gint/keycodes.h (gint's include/ folder)." >&2
  exit 2
fi
out="${TMPDIR:-/tmp}/mathlink-test_ui.$$"
cc -std=gnu11 -w -I stubs -I "$GINT_INCLUDE" -I ../calculator -o "$out" test_ui.c ../calculator/tasks.c ../calculator/phrases.c
passed=0
for i in $(seq 1 20); do
  if "$out" "$i"; then passed=$((passed + 1)); else echo "test $i FAILED"; rm -f "$out"; exit 1; fi
done
rm -f "$out"
echo "$passed tests passed"
