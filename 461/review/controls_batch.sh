#!/bin/bash
cd "$HOME/ref461"
: > positive_controls.out
for pair in 70:34 73:35 76:36 77:37 80:38 83:39 85:40 88:41 90:42; do
  t=${pair%:*}; b=${pair#*:}
  start=$(date +%s.%N)
  line=$(taskset -c 0-7 ./search461 "$t" "$b" 2>/dev/null | head -1)
  end=$(date +%s.%N)
  echo "$line" >> positive_controls.out
  echo "positive t=$t b=$b seconds=$(echo "$end - $start" | bc) ${line:0:40}" >> controls_progress.log
done
python3 verify_found.py positive_controls.out > positive_controls_verify.out
: > variant_small.out
for pair in 2:1 3:2 4:3 5:3 6:4 7:4 8:5 9:5 10:6 11:6 12:7 13:7; do
  t=${pair%:*}; m=${pair#*:}
  for b in $((m - 1)) $m; do
    taskset -c 0-7 ./search461v "$t" "$b" nodom squares nolook 2>/dev/null | head -1 >> variant_small.out
  done
done
for t in $(seq 14 64); do
  m=$(grep -oP "^t=$t m=\K[0-9]+" mtable_search461.txt)
  for b in $((m - 1)) $m; do
    start=$(date +%s.%N)
    line=$(timeout 600 taskset -c 0-7 ./search461v "$t" "$b" nodom squares nolook 2>/dev/null | head -1)
    end=$(date +%s.%N)
    echo "t=$t b=$b m=$m seconds=$(echo "$end - $start" | bc) $line" >> variant_table.out
  done
done
grep -h FOUND variant_small.out > variant_found_lines.txt
grep -oP "FOUND.*" variant_table.out >> variant_found_lines.txt
echo "controls batch done" >> controls_progress.log
