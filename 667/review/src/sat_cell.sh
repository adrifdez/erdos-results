#!/bin/bash
p=$1; q=$2; m=$3; N=$4; tmo=${5:-600}
base=${REF_BASE:-$PWD}
src=$(cd "$(dirname "$0")" && pwd)
w=$base/work/sat_${p}_${q}_${m}_${N}
mkdir -p $w
log=$base/logs/sat_${p}_${q}_${m}_${N}.log
python3 $src/sat_encode.py $p $q $m $N sb $w/f.cnf
echo "cell p=$p q=$q m=$m N=$N cnf: $(head -1 $w/f.cnf)" > $log
s=$(date +%s.%N)
timeout $tmo "${CADICAL:-cadical}" -q $w/f.cnf $w/proof.drat > $w/cad.out 2>&1
rc=$?
e=$(date +%s.%N)
echo "cadical rc=$rc ($(grep -m1 '^s ' $w/cad.out)) secs=$(echo "$e - $s" | bc)" >> $log
if [ $rc -eq 20 ]; then
    echo "proof bytes $(stat -c %s $w/proof.drat)" >> $log
    timeout $tmo "${DRAT_TRIM:-drat-trim}" $w/f.cnf $w/proof.drat -t $tmo > $w/drat.out 2>&1
    echo "drat-trim rc=$?: $(grep -E '^s ' $w/drat.out | head -2 | tr '\n' ' ')" >> $log
    tail -4 $w/drat.out | sed 's/^/  drat| /' >> $log
fi
rm -rf $w
