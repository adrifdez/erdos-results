#!/bin/bash
cd ~/jobs/ref711
mkdir -p side31 brute31
for c in "27 62" "27 63" "28 65" "28 66"; do
  set -- $c
  f=side31/v2_n$1_t$2.log
  [ -f $f ] && grep -q secs= $f && continue
  ./crt711 $1 $2 0 999999999999 -o side31/v2_def_n$1_t$2.txt > $f.tmp && mv $f.tmp $f
done
while read n t lo hi; do
  f=brute31/n${n}_t${t}_${lo}.log
  [ -f $f ] && grep -q deficient= $f && continue
  ./brute711 $n $t $lo $hi -o brute31/n${n}_t${t}_${lo}.def > $f.tmp && mv $f.tmp $f
done < brute31_ranges.txt
for c in $(seq 0 7); do
  lo=$((c*1351350)); hi=$(((c+1)*1351350))
  f=side31/v2_n29_t68_c$c.log
  [ -f $f ] && grep -q secs= $f && continue
  ./crt711 29 68 $lo $hi -o side31/v2_n29_t68_c$c.def > $f.tmp && mv $f.tmp $f
done
echo SIDE31_DONE > side31/done.txt
