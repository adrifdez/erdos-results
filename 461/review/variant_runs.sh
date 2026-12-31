#!/bin/bash
cd "$HOME/ref461"
log=$1
shift
for item in "$@"; do
  t=$(echo "$item" | cut -d: -f1)
  b=$(echo "$item" | cut -d: -f2)
  flags=$(echo "$item" | cut -d: -f3 | tr ',' ' ')
  start=$(date +%s.%N)
  line=$(timeout 1800 taskset -c 0-7 ./search461v "$t" "$b" $flags 2>/dev/null | tr '\n' ' ')
  status=$?
  end=$(date +%s.%N)
  echo "t=$t b=$b flags=[$flags] status=$status seconds=$(echo "$end - $start" | bc) $line" >> "$log"
done
echo "stream done" >> "$log"
