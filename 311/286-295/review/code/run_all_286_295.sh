#!/bin/bash
cd "$(dirname "$0")"
ulimit -v 40000000
pin="taskset -c 8-15 nice -n 19"
out=logs286
mkdir -p $out
stamp() { echo "$(date -u +%FT%TZ) $*" >> $out/phases.txt; }
value_of() { grep -h "^$1 " claimed_values_286_295.txt claimed_values_233_285.txt | head -1 | cut -d' ' -f2; }

stamp "start C ratio"
for n in $(seq 286 295); do
  $pin ./delta311c $n $(value_of $n) 2 24 54 8 ratio > $out/C_ratio_$n.log 2>&1
  grep -h "^RESULTC\|^FATAL" $out/C_ratio_$n.log >> $out/C_ratio_summary.txt
done
stamp "start C prime"
for n in $(seq 286 295); do
  $pin ./delta311c $n $(value_of $n) 2 27 54 8 prime > $out/C_prime_$n.log 2>&1
  grep -h "^RESULTC\|^FATAL" $out/C_prime_$n.log >> $out/C_prime_summary.txt
done
stamp "start A"
for n in $(seq 286 295); do
  $pin ./delta311 $n $(value_of $n) 2 44 8 > $out/A_$n.log 2>&1
  grep -h "^RESULT\|^FATAL" $out/A_$n.log | tail -1 >> $out/A_summary.txt
done
stamp "start controls that must pass"
for n in 283 284 285; do
  $pin ./delta311c $n $(value_of $n) 2 24 54 8 ratio > $out/ctrl_C_$n.log 2>&1
  grep -h "^RESULTC\|^FATAL" $out/ctrl_C_$n.log >> $out/controls_pass.txt
  $pin ./delta311c $n $(value_of $n) 2 27 54 8 prime > $out/ctrl_Cprime_$n.log 2>&1
  grep -h "^RESULTC\|^FATAL" $out/ctrl_Cprime_$n.log >> $out/controls_pass.txt
done
for spec in "220 44" "232 44"; do
  set -- $spec
  echo "A N=$1: $($pin ./delta311 $1 $(grep -h "^$1 " published_values.txt claimed_values.txt | head -1 | cut -d' ' -f2) 2 $2 8 2>&1 | grep -E '^RESULT|^FATAL' | tail -1)" >> $out/controls_pass.txt
done
for spec in "26 100" "27 100" "30 100" "33 1000" "37 1000" "40 1000" "43 1000" "45 1000" "46 1000" "48 1000" "50 1000"; do
  set -- $spec
  $pin python3 compare_c_brute_286_295.py $1 $(grep "^$1 " published_values.txt | cut -d' ' -f2) $2 8 >> $out/brute_compare.txt 2>&1
done
stamp "start controls that must fail"
fail_run() {
  label=$1; shift
  echo "$label: $($pin ./delta311c "$@" 2>&1 | grep -E '^RESULTC|^FATAL')" >> $out/controls_fail.txt
}
frac() { python3 -c "from fractions import Fraction as F; x=$1; print(f'{x.numerator}/{x.denominator}')"; }
v290=$(value_of 290); v291=$(value_of 291); v293=$(value_of 293); v295=$(value_of 295); v286=$(value_of 286)
fail_run "C N=291 given claim of N=290 (larger)" 291 $v290 2 24 54 8 ratio
fail_run "C N=293 given claim of N=292 (larger)" 293 $(value_of 292) 2 24 54 8 ratio
fail_run "C N=295 given claim of N=294 (larger)" 295 $(value_of 294) 2 24 54 8 ratio
fail_run "C N=291 numerator+1" 291 $(frac "F('$v291')+F(1,F('$v291').denominator)") 2 24 54 8 ratio
fail_run "C N=295 claim*1.01" 295 $(frac "F('$v295')*F(101,100)") 2 24 54 8 ratio
fail_run "C N=286 claim*1.01" 286 $(frac "F('$v286')*F(101,100)") 2 24 54 8 ratio
fail_run "C N=293 numerator-1 (smaller)" 293 $(frac "F('$v293')-F(1,F('$v293').denominator)") 2 24 54 8 ratio
for n in 286 289 291 293 295; do
  fail_run "C mutant shift N=$n" $n $(value_of $n) 2 24 54 8 ratio shift
  fail_run "C mutant skipN N=$n" $n $(value_of $n) 2 24 54 8 ratio skipN
done
echo "A N=293 claim*2: $($pin ./delta311 293 $(frac "F('$v293')*2") 2 44 8 2>&1 | grep -E '^RESULT|^FATAL' | tail -1)" >> $out/controls_fail.txt
echo "A N=291 claim of N=290: $($pin ./delta311 291 $v290 2 44 8 2>&1 | grep -E '^RESULT|^FATAL' | tail -1)" >> $out/controls_fail.txt
$pin python3 compare_c_brute_286_295.py 33 1/33599412 1000 8 shift >> $out/brute_compare.txt 2>&1
$pin python3 compare_c_brute_286_295.py 45 $(grep "^45 " published_values.txt | cut -d' ' -f2) 1000 8 skipN >> $out/brute_compare.txt 2>&1
stamp "start B"
for n in $(seq 286 295); do
  $pin python3 stage1_exact.py $n $(value_of $n) 2 40 perbit 52 > $out/B_$n.log 2>&1
  grep -h "^STAGE1EXACT\|Error" $out/B_$n.log >> $out/B_summary.txt
done
echo "B N=291 claim of N=290: $($pin python3 stage1_exact.py 291 $v290 2 40 perbit 52 2>&1 | grep -E '^STAGE1EXACT|Error')" >> $out/controls_fail.txt
stamp "all done"
