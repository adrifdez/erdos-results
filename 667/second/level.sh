#!/bin/bash
set -euo pipefail
if [ $# -lt 7 ]; then
    echo "usage: level.sh gen p q m mode dir n [procs] [paranoid] [seconds] [max_per_worker]" >&2
    exit 2
fi
gen=$1 p=$2 q=$3 m=$4 mode=$5 dir=$6 n=$7 procs=${8:-1} paranoid=${9:-0} seconds=${10:-0} cap=${11:-0}
prev="$dir/$((n - 1)).g6"
[ -f "$prev" ] || { echo "missing $prev" >&2; exit 2; }
tmp="$dir/.work$n"
rm -rf "$tmp"
mkdir -p "$tmp"
limit=()
[ "$seconds" -gt 0 ] && limit=(timeout -s KILL "$seconds")
pids=()
for ((r = 0; r < procs; r++)); do
    "${limit[@]}" "$gen" extend "$p" "$q" "$m" "$mode" "$prev" "$tmp/part$r" "$r" "$procs" "$paranoid" "$cap" \
        "$tmp/stop" 2>"$tmp/log$r" &
    pids+=($!)
done
failed=0 timed=0 sized=0 stopped=0
for pid in "${pids[@]}"; do
    code=0
    wait "$pid" || code=$?
    case "$code" in
        0) ;;
        3) sized=1 ;;
        4) stopped=1 ;;
        124 | 137) timed=1 ;;
        *) failed=1 ;;
    esac
done
status=0
if [ "$failed" -eq 1 ]; then
    status=1
elif [ "$timed" -eq 1 ]; then
    status=124
elif [ "$sized" -eq 1 ]; then
    status=125
elif [ "$stopped" -eq 1 ]; then
    status=1
fi
if [ "$status" -ne 0 ]; then
    [ "$status" -eq 1 ] && cat "$tmp"/log* >&2
    rm -rf "$tmp"
    [ "$status" -eq 1 ] && echo "worker failed at n=$n" >&2
    exit "$status"
fi
case "$mode" in
    S | A) LC_ALL=C sort -u -S 2G -T "$tmp" "$tmp"/part* >"$tmp/all" ;;
    *) cat "$tmp"/part* >"$tmp/all" ;;
esac
awk '$1 == "parents" {for (i = 1; i < NF; i += 2) s[$i] += $(i + 1); if ($NF + 0 > worst) worst = $NF + 0}
     END {printf "parents %d nodes %d valid %d output %d nauty %d cpu %.1f slowest %.1f\n",
          s["parents"], s["nodes"], s["valid"], s["output"], s["nauty"], s["time"], worst}' \
    "$tmp"/log* >"$dir/$n.stats"
mv "$tmp/all" "$dir/$n.g6"
rm -rf "$tmp"
wc -l <"$dir/$n.g6"
