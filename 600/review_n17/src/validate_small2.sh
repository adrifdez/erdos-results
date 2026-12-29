#!/bin/bash
cd "$(dirname "$0")/.." || exit 1
out=logs/validate_small2.log
: > "$out"
while read -r n k best; do
  for m in "$best" "$((best + 1))"; do
    for mode in bound profiles; do
      flags="--bound"
      [ "$mode" = profiles ] && flags="--bound --profiles"
      tag="small2${mode}_n${n}_k${k}_m${m}"
      python3 src/split.py "$n" "$k" "$m" --workers 2 $flags --tag "$tag" > /dev/null 2>&1
      python3 src/summarize.py "$tag" | tail -2 | tr '\n' ' ' | sed "s/^/$mode n=$n k=$k m>=$m brute_M=$best: /" >> "$out"
      echo >> "$out"
    done
  done
done < <(python3 - <<'PY'
import re
for line in open("logs/brute_small.log"):
    n = int(re.search(r"n=(\d+)", line).group(1))
    if n < 5:
        continue
    for k in (2, 3):
        print(n, k, re.search(rf"M_{k}=(\d+)", line).group(1))
PY
)
echo done >> "$out"
