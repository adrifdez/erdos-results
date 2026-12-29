#!/usr/bin/env bash
set -u
cd "$(dirname "$0")"
trap 'trap - TERM INT; kill 0; exit 143' TERM INT
export OMP_NUM_THREADS="${THREADS:-8}"
SEARCH5="${SEARCH5:-5 16 16 1}"
SEARCH6="${SEARCH6:-6 16 16 1}"
mkdir -p bin logs out work
status=0

gcc -O3 -march=native -fopenmp -o bin/dissect dissect.c || exit 1
gcc -O2 -o bin/verify verify.c || exit 1
gcc -O2 -o bin/cells cells.c || exit 1

generate() {
  local n=$1 directory=out/n$1 parameters="$*"
  if [ -f "$directory/summary.txt" ] && [ "$(cat "$directory/parameters.txt" 2>/dev/null)" = "$parameters" ]; then
    echo "n=$n: dissections already generated with parameters $parameters"
    return 0
  fi
  if [ "$(cat "work/n$n/parameters.txt" 2>/dev/null)" != "$parameters" ]; then
    rm -rf "work/n$n"
  fi
  mkdir -p "work/n$n"
  echo "$parameters" > "work/n$n/parameters.txt"
  echo "n=$n: dissect $parameters"
  local start=$SECONDS
  bin/dissect "$@" "work/n$n" 2>&1 | tee -a "logs/dissect_n$n.log"
  local code=${PIPESTATUS[0]}
  echo "n=$n: search and writing took $((SECONDS - start)) s" | tee -a "logs/dissect_n$n.log"
  [ "$code" = "0" ] || return 1
  rm -rf "$directory"
  mkdir -p "$directory"
  mv "work/n$n"/r*.txt "work/n$n/summary.txt" "$directory/"
  cp "work/n$n/parameters.txt" "$directory/parameters.txt"
  rm -rf "work/n$n"
}

generate $SEARCH5 || status=1
generate $SEARCH6 || status=1

timed() {
  local name=$1 start=$SECONDS
  shift
  "$@" > "logs/$name.log" 2>&1 || status=1
  echo "$name ($((SECONDS - start)) s): $(tail -1 "logs/$name.log")"
}

for n in 5 6; do
  timed "verify_n$n" bin/verify "$n" "out/n$n"
  timed "cells_n$n" bin/cells "$n" "out/n$n"
  timed "cellgrid_n$n" python3 cellgrid.py "$n" "out/n$n" 3e8
done

bash controls.sh > logs/controls.log 2>&1 || status=1
cat logs/controls.log

bash reproduce.sh > logs/reproduce.log 2>&1 || status=1
cat logs/reproduce.log

for n in 5 6; do
  (cd out && tar -cf - "n$n" | xz -9 -T"${THREADS:-8}" > "n$n.tar.xz.tmp" && mv "n$n.tar.xz.tmp" "n$n.tar.xz") || status=1
  rm -rf "work/unpacked$n"
  mkdir -p "work/unpacked$n"
  tar -xJf "out/n$n.tar.xz" -C "work/unpacked$n" || status=1
  bin/verify "$n" "work/unpacked$n/n$n" > "logs/verify_unpacked_n$n.log" 2>&1 || status=1
  echo "unpacked archive n$n: $(tail -1 "logs/verify_unpacked_n$n.log")"
  rm -rf "work/unpacked$n"
done
(cd out && sha256sum n5.tar.xz n6.tar.xz n5/summary.txt n6/summary.txt n5/r*.txt n6/r*.txt) > logs/sha256.txt

echo "run.sh exit status $status"
exit "$status"
