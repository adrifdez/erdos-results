#!/bin/bash
set -euo pipefail
p=$1; q=$2; m=$3; maxn=${4:-64}; mode=${5:-filter}
base=${REF_BASE:-$PWD}
src=$(cd "$(dirname "$0")" && pwd)
dir=$base/work/lev_${p}_${q}_${m}_$mode
mkdir -p "$dir"
export TMPDIR=$dir
log=$base/logs/levels_${p}_${q}_${m}${5:+_$mode}.log
n=${RESUME:-1}
if [ "$n" -eq 1 ]; then
    echo "@" > "$dir/L1.g6"
    echo "cell p=$p q=$q m=$m" > "$log"
else
    echo "resume at level $n from saved L$n.g6 ($(wc -l < "$dir/L$n.g6") classes)" >> "$log"
fi
while [ $n -lt $maxn ]; do
    cnt=$(wc -l < "$dir/L$n.g6")
    echo "level $n classes $cnt" >> "$log"
    if [ "$cnt" -eq 0 ]; then break; fi
    split -n l/${SPLITS:-1} -d "$dir/L$n.g6" "$dir/part$n."
    for f in "$dir"/part$n.*; do
        ( "${EXTEND:-$base/extend}" $p $q $m $mode < "$f" 2>>"$log" | nauty-labelg -q > "$f.canon" ) &
    done
    wait
    cat "$dir"/part$n.*.canon | LC_ALL=C sort -u -S 1G > "$dir/L$((n+1)).g6"
    rm -f "$dir"/part$n.*
    if [ $n -gt 2 ]; then rm -f "$dir/L$((n-2)).g6"; fi
    n=$((n+1))
done
last=$((n-1))
if [ "$(wc -l < "$dir/L$n.g6")" -ne 0 ]; then echo "INCOMPLETE at level $n" >> "$log"; exit 3; fi
echo "RESULT p=$p q=$q m=$m N=$n count_at_N-1=$(wc -l < "$dir/L$last.g6")" >> "$log"
cp "$dir/L$last.g6" "$base/data/extremal_${p}_${q}_${m}_$mode.g6"
rm -rf "$dir"
