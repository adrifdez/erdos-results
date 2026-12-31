#!/bin/bash
cd "$HOME/ref461"
mkdir -p sat
log=$1
limit=$2
shift 2
for pair in "$@"; do
  t=${pair%:*}; b=${pair#*:}
  cnf=sat/t${t}_b${b}.cnf
  encoded=$(taskset -c 0-7 python3 sat461.py encode "$t" "$b" "$cnf")
  start=$(date +%s.%N)
  timeout "$limit" taskset -c 0-7 cadical -q "$cnf" > "sat/t${t}_b${b}.model"
  status=$?
  end=$(date +%s.%N)
  verdict=$(grep -m1 '^s ' "sat/t${t}_b${b}.model")
  extra=""
  if [ "$status" = "10" ]; then extra=$(taskset -c 0-7 python3 sat461.py decode "$t" "$b" "sat/t${t}_b${b}.model"); fi
  echo "t=$t b=$b status=$status seconds=$(echo "$end - $start" | bc) [$verdict] $encoded $extra" >> "$log"
  rm -f "$cnf"
done
echo "stream done" >> "$log"
