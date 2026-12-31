#!/bin/bash
set -u
cd "$(dirname "$0")"
BIN=${BIN:-./ref1108_b0}
LO=${LO:-1}
HI=${HI:-22}
TH=${TH:-2}
for n in $(seq "$LO" "$HI"); do
  nice -n 19 "$BIN" N="$n" full=1 verify=0 threads="$TH"
  nice -n 19 "$BIN" N="$n" full=1 verify=0 threads="$TH" ps=0
  nice -n 19 "$BIN" N="$n" full=1 verify=0 threads="$TH" ps=0 lonly=0
  nice -n 19 "$BIN" N="$n" full=1 verify=0 threads="$TH" lonly=0
  if [ "$n" -ge 4 ]; then
    nice -n 19 "$BIN" N="$n" full=1 verify=0 threads="$TH" ps=0 a=3
    nice -n 19 "$BIN" N="$n" full=1 verify=0 threads="$TH" ps=20 a=$(( n - 1 < 20 ? n - 1 : 20 ))
  fi
done
