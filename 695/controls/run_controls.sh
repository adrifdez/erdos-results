#!/bin/bash
set -euo pipefail
binary=$1
brute=$2
outdir=$3
mkdir -p "$outdir"
cases="6:100000 8:200000 10:1000000 12:4000000 9:3999999 11:2718281 7:65537 13:4000000 5:4000000 4:4000000"
files=()
for spec in $cases; do
  h=${spec%%:*}
  b=${spec##*:}
  for k0 in 2 $((h / 2 > 2 ? h / 2 : 2)) $((h - 1 > 2 ? h - 1 : 2)) $h; do
    for small in 64 4194304; do
      for threads in 1 4; do
        f="$outdir/H${h}_B${b}_k${k0}_s${small}_t${threads}.txt"
        "$binary" "$h" "$b" "$k0" "$threads" "$small" > "$f" || true
        files+=("$f")
      done
    done
  done
done
python3 -I "$(dirname "$0")/compare_levels.py" "$brute" "${files[@]}"
