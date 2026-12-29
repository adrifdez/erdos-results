#!/bin/bash
base=${REF_BASE:-$PWD}
src=$(cd "$(dirname "$0")" && pwd)
list=$1; tmo=$2; maxn=${3:-64}
while read a b c; do
    [ -f $base/logs/levels_${a}_${b}_${c}.log ] && grep -q RESULT $base/logs/levels_${a}_${b}_${c}.log && continue
    s=$(date +%s)
    timeout $tmo taskset -c 0-7 nice -n 10 $src/levels.sh $a $b $c $maxn
    rc=$?
    [ $rc -ne 0 ] && rm -rf $base/work/lev_${a}_${b}_${c}_filter
    e=$(date +%s)
    echo "$a $b $c rc=$rc secs=$((e-s))" >> $base/logs/batch_times.log
done < $list
echo BATCHDONE $list >> $base/logs/batch_times.log
