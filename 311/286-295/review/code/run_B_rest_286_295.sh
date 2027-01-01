#!/bin/bash
cd "$(dirname "$0")"
ulimit -v 40000000
pin="taskset -c 8-15 nice -n 19"
out=logs286
stamp() { echo "$(date -u +%FT%TZ) $*" >> $out/phases.txt; }
value_of() { grep -h "^$1 " claimed_values_286_295.txt claimed_values_233_285.txt | head -1 | cut -d' ' -f2; }
waitpid=$1
while kill -0 $waitpid 2>/dev/null; do sleep 10; done
grep -h "^STAGE1EXACT\|Error" $out/B_287.log >> $out/B_summary.txt
stamp "B continues in two single-threaded streams"
stream() {
  for n in "$@"; do
    $pin python3 stage1_exact.py $n $(value_of $n) 2 40 perbit 52 > $out/B_$n.log 2>&1
    grep -h "^STAGE1EXACT\|Error" $out/B_$n.log >> $out/B_summary.txt
  done
}
stream 288 289 290 291 292 &
first=$!
stream 295 294 293
echo "B N=291 claim of N=290: $($pin python3 stage1_exact.py 291 $(value_of 290) 2 40 perbit 52 2>&1 | grep -E '^STAGE1EXACT|Error')" >> $out/controls_fail.txt
wait $first
stamp "all done"
