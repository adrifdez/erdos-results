#!/bin/bash
cd "$HOME/ref461"
: > mtable_search461.txt
for t in $(seq 14 64); do
  b=$((t / 2 - 6))
  [ $b -lt 1 ] && b=1
  while true; do
    start=$(date +%s.%N)
    line=$(taskset -c 0-7 ./search461 "$t" "$b" 2>/dev/null | head -1)
    end=$(date +%s.%N)
    case "$line" in
      FOUND*) echo "t=$t m=$b seconds_at_m=$(echo "$end - $start" | bc) $line" >> mtable_search461.txt; echo "$line" >> mtable_found_lines.txt; break;;
      NONE*) last_none_seconds=$(echo "$end - $start" | bc); b=$((b + 1));;
      *) echo "t=$t b=$b ERROR" >> mtable_search461.txt; break;;
    esac
  done
  echo "t=$t none_at_m_minus_1_seconds=$last_none_seconds" >> mtable_search461.txt
done
python3 verify_found.py mtable_found_lines.txt > mtable_verify.txt
: > search2_compare.txt
for t in $(seq 14 64); do
  m=$(grep -oP "^t=$t m=\K[0-9]+" mtable_search461.txt)
  [ -z "$m" ] && continue
  for b in $((m - 1)) $m; do
    start=$(date +%s.%N)
    line=$(timeout 900 taskset -c 0-7 python3 search2.py "$t" "$b" 2>&1 | cut -c1-160)
    status=$?
    end=$(date +%s.%N)
    echo "t=$t b=$b m_search461=$m status=$status seconds=$(echo "$end - $start" | bc) $line" >> search2_compare.txt
  done
done
echo done >> search2_compare.txt
