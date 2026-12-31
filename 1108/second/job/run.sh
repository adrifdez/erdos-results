#!/usr/bin/env bash
set -euo pipefail
cd "$(dirname "$0")"
THREADS=${THREADS:-8}
NS=${NS:-"33 34 35 36"}
mkdir -p out

if [ ! -x powerful_sums ] || [ powerful_sums.cpp -nt powerful_sums ]; then
  g++ -O3 -march=native -std=c++17 -o powerful_sums powerful_sums.cpp -lgmp -lpthread
fi
{
  echo "compiler $(g++ --version | head -1)"
  echo "source_sha256 $(sha256sum powerful_sums.cpp | cut -d' ' -f1)"
  echo "threads $THREADS"
} > out/build_info.txt

for n in $NS; do
  if [ -f out/N$n.txt ] && grep -qx complete out/N$n.txt; then
    echo "N=$n already finished, skipping"
    continue
  fi
  echo "N=$n start $(date -Is) threads=$THREADS"
  nice -n 19 ./powerful_sums --n "$n" --threads "$THREADS" --out out/N$n.txt > out/N$n.stdout 2> out/N$n.log
  echo "N=$n done $(date -Is)"
done

line="SUMMARY"
for n in $NS; do
  c=$(awk '$1 == "C" {print $2}' out/N$n.txt)
  hits=$(awk '$1 == "powerful_count" {print $2}' out/N$n.txt)
  seconds=$(awk '$1 == "seconds_total" {print $2}' out/N$n.txt)
  line="$line | N=$n C=$c powerful=$hits seconds=$seconds"
done
echo "$line" | tee out/summary.txt
