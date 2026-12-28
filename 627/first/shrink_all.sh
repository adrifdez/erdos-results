#!/usr/bin/env bash
set -euo pipefail
export LC_ALL=C
input="$1"
independence="$2"
chromatic="$3"
output="$4"
threads="$5"
nauty-labelg -q "$input" | sort -u > "$output.seen"
cp "$output.seen" "$output.layer"
while [ -s "$output.layer" ]; do
  ./shrink "$output.layer" "$independence" "$chromatic" "$threads" | nauty-labelg -q | sort -u > "$output.next"
  comm -13 "$output.seen" "$output.next" > "$output.layer"
  sort -m -u "$output.seen" "$output.layer" > "$output.merged"
  mv "$output.merged" "$output.seen"
  echo "new $(wc -l < "$output.layer") total $(wc -l < "$output.seen")"
done
mv "$output.seen" "$output"
rm -f "$output.layer" "$output.next"
