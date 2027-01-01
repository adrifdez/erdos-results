#!/bin/bash
set -u
cd "$(dirname "$0")/.."
C=code
B=code/broken
T=tests
mkdir -p $B $T
python3 $C/make_broken.py $C $B
for v in sieve1_zero sieve1_offset; do gcc -O3 -march=native -fopenmp -o $B/$v $B/$v.c; done
gcc -O3 -march=native -fopenmp -o $B/sieve2_mask $B/sieve2_mask.c
for v in lloop1_floor lloop1_range; do gcc -O3 -march=native -fopenmp -o $B/$v $B/$v.c -lgmp -lm; done

count_s() { grep -c '^S ' "$1"; }
has_x() { grep -qx "S $2" "$1" && echo yes || echo no; }

printf "1009 1013\n3 101 103 107\n2 59 61\n" > $T/mini1.txt
printf "3 1009 1013 101\n4 103 107 59 61\n" > $T/mini2.txt
echo "== agreement: sieve1 and sieve2 versus direct evaluation, same 7 primes in different roles"
for spec in "52 1 2000000" "6 1 2000000" "52 999999999937 1000001999999"; do
  set -- $spec
  tag=$1_$2
  $C/sieve1 $1 $2 $3 $T/mini1.txt 0 100000 2 | grep '^S ' | sort -n -k2 > $T/ag1_$tag
  $C/sieve2 $1 $2 $3 $T/mini2.txt 2 | grep '^S ' | sort -n -k2 > $T/ag2_$tag
  python3 $C/direct_check.py $1 $2 $3 1009,1013,101,103,107,59,61 > $T/mini_direct_$tag.out
  grep '^S ' $T/mini_direct_$tag.out | sort -n -k2 > $T/ag3_$tag
  cmp -s $T/ag1_$tag $T/ag3_$tag && a=agree || a=differ
  cmp -s $T/ag2_$tag $T/ag3_$tag && b=agree || b=differ
  [ $a = agree ] && [ $b = agree ] && r=PASS || r=FAIL
  echo "k=$1 x=[$2,$3] direct=$(wc -l < $T/ag3_$tag) sieve1=$(wc -l < $T/ag1_$tag) ($a) sieve2=$(wc -l < $T/ag2_$tag) ($b) $r"
done
cp $T/mini_direct_52_1.out $T/mini_direct_52.out

N4=1000037
echo "== control k=4: every x in [1,$N4] must survive and be a square"
for prog in sieve1 sieve2; do
  if [ $prog = sieve1 ]; then $C/sieve1 4 1 $N4 data/primes1_4.txt 0 1000000 2 > $T/k4_$prog.out
  else $C/sieve2 4 1 $N4 data/primes2_4.txt 2 > $T/k4_$prog.out; fi
  n=$(count_s $T/k4_$prog.out)
  ex=$(python3 $C/exact_check.py survivors 4 $T/k4_$prog.out)
  [ "$n" = "$N4" ] && r=PASS || r=FAIL
  echo "$prog k=4 survivors=$n expected=$N4 $ex $r"
done

echo "== control k=6: x=2 must survive in [1,10^9]; exact squares must be exactly [2]"
for prog in sieve1 sieve2; do
  if [ $prog = sieve1 ]; then $C/sieve1 6 1 1000000000 data/primes1_6.txt 0 1000000 2 > $T/k6_$prog.out
  else $C/sieve2 6 1 1000000000 data/primes2_6.txt 2 > $T/k6_$prog.out; fi
  ex=$(python3 $C/exact_check.py survivors 6 $T/k6_$prog.out)
  [ "$(has_x $T/k6_$prog.out 2)" = yes ] && echo "$ex" | grep -q "squares 1 \[2\]" && r=PASS || r=FAIL
  echo "$prog k=6 survivors=$(count_s $T/k6_$prog.out) has_x2=$(has_x $T/k6_$prog.out 2) $ex $r"
done

echo "== broken variants: each must be caught by at least one control (CAUGHT)"
$B/sieve1_zero 4 1 $N4 data/primes1_4.txt 0 1000000 2 > $T/b_zero_k4.out
n=$(count_s $T/b_zero_k4.out)
$B/sieve1_zero 52 1 2000000 $T/mini1.txt 0 100000 2 | grep '^S ' | sort -n -k2 > $T/b_zero_mini
grep '^S ' $T/mini_direct_52.out | sort -n -k2 > $T/ref_mini
cmp -s $T/b_zero_mini $T/ref_mini && m=agree || m=differ
[ "$n" != "$N4" ] || [ $m = differ ] && r=CAUGHT || r=MISSED
echo "sieve1_zero: k=4 survivors=$n (expected $N4), mini-vs-direct=$m $r"

$B/sieve1_offset 6 1 1000000000 data/primes1_6.txt 0 1000000 2 > $T/b_off_k6.out
h=$(has_x $T/b_off_k6.out 2)
$B/sieve1_offset 52 1 2000000 $T/mini1.txt 0 100000 2 | grep '^S ' | sort -n -k2 > $T/b_off_mini
cmp -s $T/b_off_mini $T/ref_mini && m=agree || m=differ
[ $h = no ] || [ $m = differ ] && r=CAUGHT || r=MISSED
echo "sieve1_offset: k=6 has_x2=$h, mini-vs-direct=$m $r"

$B/sieve2_mask 4 1 $N4 data/primes2_4.txt 2 > $T/b_mask_k4.out
n=$(count_s $T/b_mask_k4.out)
[ "$n" != "$N4" ] && r=CAUGHT || r=MISSED
echo "sieve2_mask: k=4 survivors=$n (expected $N4) $r"

for v in lloop1_floor lloop1_range; do
  python3 $C/planted.py data/params_52.json $B/$v $C/lloop2.py > $T/b_$v.planted
  f=$(grep -c 'lloop1 .* FAIL' $T/b_$v.planted)
  [ "$f" -gt 0 ] && r=CAUGHT || r=MISSED
  echo "$v: planted lloop1 failures=$f $r"
done
echo "== done"
