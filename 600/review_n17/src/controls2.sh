#!/bin/bash
cd "$(dirname "$0")/.." || exit 1
workers=${WORKERS:-2}
out=logs/controls2.log
echo "start $(date -Is) workers=$workers" >> "$out"
while read -r n k best; do
  [ -z "$n" ] && continue
  m=$((best + 1))
  tag="c2_n${n}_k${k}_m${m}"
  python3 src/split.py "$n" "$k" "$m" --workers "$workers" --bound --hybrid --tag "$tag" > "logs/$tag.out" 2>&1 < /dev/null
  python3 src/summarize.py "$tag" >> "$out"
  sat_tag="c2sat_n${n}_k${k}_m${best}"
  python3 src/split.py "$n" "$k" "$best" --workers "$workers" --bound --hybrid --noproof --stop-on-sat --tag "$sat_tag" > "logs/$sat_tag.out" 2>&1 < /dev/null
  python3 src/summarize.py "$sat_tag" | grep -E "SAT case|complete" | sed "s/^/  [m>=$best] /" >> "$out"
  echo "step done n=$n k=$k $(date -Is)" >> "$out"
done < "${SPEC_FILE:-src/control_specs.txt}"
echo "all controls done $(date -Is)" >> "$out"
