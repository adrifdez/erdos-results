#!/usr/bin/env bash
set -euo pipefail
export LC_ALL=C
input="$1"; alpha="$2"; chi="$3"; output="$4"
nauty-labelg -q "$input" | sort -u > "$output.all"
cp "$output.all" "$output.layer"
while [ -s "$output.layer" ]; do
  taskset -c 0-7 nice -n 10 ../tools/inspect children 4 "$alpha" "$chi" < "$output.layer" 2> /dev/null | nauty-labelg -q | sort -u > "$output.next"
  comm -23 "$output.next" "$output.all" > "$output.layer"
  sort -m -u "$output.all" "$output.layer" > "$output.tmp"
  mv "$output.tmp" "$output.all"
  echo "layer $(wc -l < "$output.layer") total $(wc -l < "$output.all")"
done
mv "$output.all" "$output"
rm -f "$output.layer" "$output.next"
