#!/usr/bin/env bash
# Runs every tests/*_test.c natively with the system C compiler. A test file
# names the module sources it needs on a first line like
#   // sources: mech/water.c mech/vehicle.c
# Pure modules (simulation, rules, AI) test here; anything that draws is
# checked with the shot rig in a game instead.
set -euo pipefail
ROOT="$(cd "$(dirname "${BASH_SOURCE[0]}")/.." && pwd)"
OUT="$ROOT/tests/.bin"
mkdir -p "$OUT"
fail=0
for t in "$ROOT"/tests/*_test.c; do
  [ -e "$t" ] || continue
  name="$(basename "${t%.c}")"
  srcs="$(sed -n '1s|^// sources: ||p' "$t")"
  inc=""; for d in "$ROOT"/*/; do inc="$inc -I $d"; done
  # shellcheck disable=SC2086
  cc -std=c99 -O1 -ffp-contract=off -D_DEFAULT_SOURCE -Wall -Wextra -Wshadow -Werror -fsanitize=address,undefined -I "$ROOT/core" $inc \
    "$t" "$ROOT/tests/native_log.c" $(for s in $srcs; do echo "$ROOT/$s"; done) -lm -o "$OUT/$name"
  "$OUT/$name" || fail=1
done
exit $fail
