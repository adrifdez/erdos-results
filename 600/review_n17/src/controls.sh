#!/bin/bash
cd "$(dirname "$0")/.." || exit 1
workers=${WORKERS:-2}
out=logs/controls.log
echo "start $(date -Is) workers=$workers" >> "$out"
for spec in "13 3 45" "13 2 39" "14 3 52" "14 2 44" "15 3 60" "15 2 51" "16 3 64" "16 2 57"; do
  read -r n k best <<< "$spec"
  m=$((best + 1))
  tag="ctrl_n${n}_k${k}_m${m}"
  python3 src/split.py "$n" "$k" "$m" --workers "$workers" --tag "$tag" > "logs/$tag.out" 2>&1
  python3 src/summarize.py "$tag" >> "$out"
  if ! grep -q "status=SAT" "logs/ctrl_sat_n${n}_k${k}_m${best}.out" 2>/dev/null; then
    python3 src/plain.py "$n" "$k" "$best" --timeout 900 > "logs/ctrl_sat_n${n}_k${k}_m${best}.out" 2>&1
  fi
  cat "logs/ctrl_sat_n${n}_k${k}_m${best}.out" >> "$out"
  echo "step done $(date -Is)" >> "$out"
done
echo "all controls done $(date -Is)" >> "$out"
