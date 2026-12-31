#!/bin/bash
set -u
cd "$(dirname "$0")"
TH=${TH:-2}
LO=${LO:-24}
HI=${HI:-32}
for n in $(seq "$LO" "$HI"); do
  nice -n 19 ./ref1108_b0 N="$n" threads="$TH" deep=16
  nice -n 19 ./ref1108_b0 N="$n" threads="$TH" deep=16 ps=0 a=$(( n / 2 - 1 ))
done
