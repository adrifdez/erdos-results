#!/usr/bin/env bash
set -euo pipefail
export LC_ALL=C
[ $(($# % 3)) = 0 ] && [ $# -gt 0 ] || { echo "usage: compare.sh LABEL FIRST SECOND [LABEL FIRST SECOND ...]" >&2; exit 2; }
work="$(mktemp -d "$PWD/compare.XXXXXX")"
trap 'rm -rf "$work"' EXIT
canonical() {
  [ -f "$1" ] || { echo "missing $1" >&2; return 1; }
  nauty-labelg -q "$1" "$2.raw"
  [ "$(wc -l < "$1")" = "$(wc -l < "$2.raw")" ] || { echo "labelg lost graphs of $1" >&2; return 1; }
  sort -u "$2.raw" > "$2"
}
status=0
while [ $# -gt 0 ]; do
  canonical "$2" "$work/first"
  canonical "$3" "$work/second"
  only_first="$(comm -23 "$work/first" "$work/second" | wc -l)"
  only_second="$(comm -13 "$work/first" "$work/second" | wc -l)"
  verdict=EQUAL
  [ "$only_first$only_second" = 00 ] || { verdict=DIFFERENT; status=1; }
  echo "$1: first $(wc -l < "$work/first") second $(wc -l < "$work/second") only-first $only_first only-second $only_second $verdict"
  shift 3
done
exit "$status"
