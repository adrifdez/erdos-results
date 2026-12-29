#!/bin/bash
cd "$(dirname "$0")/.." || exit 1
out=logs/validate_small.log
: > "$out"
while read -r n k best; do
  for m in "$best" "$((best + 1))"; do
    python3 src/split.py "$n" "$k" "$m" --workers 6 --tag "small_n${n}_k${k}_m${m}" > /dev/null
    python3 src/summarize.py "small_n${n}_k${k}_m${m}" | tail -1 | sed "s/^/split n=$n k=$k m>=$m brute_M=$best:/" >> "$out"
    python3 src/plain.py "$n" "$k" "$m" | sed "s/^/brute_M=$best /" >> "$out"
  done
done < <(python3 - <<'EOF'
import re
for line in open("logs/brute_small.log"):
    n = int(re.search(r"n=(\d+)", line).group(1))
    if n < 5:
        continue
    for k in (1, 2, 3):
        print(n, k, re.search(rf"M_{k}=(\d+)", line).group(1))
EOF
)
echo done >> "$out"
