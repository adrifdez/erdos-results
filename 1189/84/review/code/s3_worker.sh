#!/bin/sh
cd "$HOME/ref1189b"
mkdir -p out/del
for i in "$@"; do
  mkdir out/del/claim_$i 2>/dev/null || continue
  sed -n "${i}p" inst/deletion_sets.txt > out/del/set$i.txt
  nice -n 19 taskset -c 0-7 ./solver3 --progress=1000000 < out/del/set$i.txt > out/del/s3_$i.txt 2> out/del/s3_$i.err
done
