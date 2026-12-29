#!/bin/bash
set -u
root=$(cd "$(dirname "$0")/.." && pwd)
src=$root/src
data=$root/data
logs=$root/logs
mkdir -p "$logs"
for tool in cellcount pairwise greedy; do : > "$logs/${tool}.log"; done
run_one() {
  local tool=$1 dim=$2 r=$3 file=$4
  case $tool in
    cellcount) "$src/cellcount" "$file" "$dim" "$r" ;;
    pairwise) "$src/pairwise" "$file" "$dim" "$r" ;;
    greedy) python3 -I "$src/greedy_check.py" "$file" "$dim" "$r" ;;
  esac
}
export -f run_one
export src
for tool in cellcount pairwise greedy; do
  {
    for r in $(seq 0 30); do echo "$tool 5 $r $data/n5/r$r.txt"; done
    for r in $(seq 0 62); do echo "$tool 6 $r $data/n6/r$r.txt"; done
  } | xargs -P 8 -L 1 bash -c 'run_one "$@"' _ | sort -t' ' -k2,2V > "$logs/${tool}.log"
  echo "$tool: $(grep -c '^PASS' "$logs/${tool}.log") PASS, $(grep -vc '^PASS' "$logs/${tool}.log") other"
done
