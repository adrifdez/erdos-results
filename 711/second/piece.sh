#!/usr/bin/env bash
set -uo pipefail
bin="$1"; n="$2"; t="$3"; pieces="$4"; out="$5"; piece="$6"; shift 6
name="$(printf 'p%03d' "$piece")"
final="$out/$name.txt"
[ -s "$final" ] && exit 0
partial="$out/$name.partial"
"$bin" sweep "$n" "$t" "$pieces" "$piece" "$@" > "$partial"
status=$?
if [ "$status" -ne 0 ]; then
  echo "$(date -u +%FT%TZ) FAILED piece=$piece status=$status" >> "$out/progress.log"
  exit 1
fi
mv "$partial" "$final"
echo "$(date -u +%FT%TZ) $(grep '^S ' "$final")" >> "$out/progress.log"
