#!/bin/sh
cd "$HOME/ref1189b"
dir=$1
shift
for idx in "$@"; do
  cnf="$dir/cube$idx.cnf"
  proof="$dir/cube$idx.lrat"
  s=$(date +%s.%N)
  r=$(nice -n 19 taskset -c 0-7 cadical -q --lrat --no-binary "$cnf" "$proof" | grep '^s ')
  m=$(date +%s.%N)
  size=$(stat -c %s "$proof")
  c=$(nice -n 19 taskset -c 0-7 ./lrat_check "$cnf" "$proof")
  e=$(date +%s.%N)
  rm -f "$proof"
  echo "cube$idx $r proof_bytes=$size solve=$(echo "$m - $s" | bc)s check=$(echo "$e - $m" | bc)s $c"
done
