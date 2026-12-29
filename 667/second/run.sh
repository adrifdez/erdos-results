#!/bin/bash
set -euo pipefail
cd "$(dirname "$0")"

PROCS=${PROCS:-8}
PASSES=${PASSES:-"1000000:120:14 8000000:600:20 30000000:2400:40"}
LEVEL_SECONDS=${LEVEL_SECONDS:-3600}
BUDGET_SECONDS=${BUDGET_SECONDS:-9000}
MIN_FREE_GB=${MIN_FREE_GB:-4}
MMAX=${MMAX:-40}
PLIST=${PLIST:-"5 6 7"}
PAIRS=${PAIRS:-}
OUT=${OUT:-out}
WORK=${WORK:-work}
PARANOID=${PARANOID:-0}

if [ "$PROCS" -gt 8 ] || [ "$PROCS" -lt 1 ]; then
    echo "PROCS must be between 1 and 8" >&2
    exit 2
fi

if [ ! -x gen667 ] || [ gen667.c -nt gen667 ] || [ nautymin.h -nt gen667 ]; then
    gcc -O3 -march=native -Wall -o gen667 gen667.c -l:libnautyL1-2.8.8.so
fi
GEN=$PWD/gen667
mkdir -p "$OUT/extremal" "$OUT/sizes" "$WORK"
start=$(date +%s)
log() { echo "[$(($(date +%s) - start))s] $*" | tee -a "$OUT/run.log"; }
elapsed() { echo $(($(date +%s) - start)); }

highest_level() {
    local dir=$1 n=1
    while [ -f "$dir/$((n + 1)).count" ]; do n=$((n + 1)); done
    echo "$n"
}

write_sizes() {
    local dir=$1 name=$2 top=$3
    : >"$OUT/sizes/$name.txt"
    for ((k = 1; k <= top; k++)); do
        [ -f "$dir/$k.count" ] || continue
        echo "$k $(cat "$dir/$k.count") $(cat "$dir/$k.meta" 2>/dev/null || echo "- 0")" >>"$OUT/sizes/$name.txt"
    done
}

prune_levels() {
    local dir=$1 keep_from=$2
    for ((k = 1; k < keep_from; k++)); do rm -f "$dir/$k.g6"; done
    return 0
}

mark_undecided() {
    local dir=$1 name=$2 reason=$3 top=$4 count=$5 bound=$6
    echo "undecided $reason $top $count $bound $SIZE_LIMIT $CELL_SECONDS" >"$dir/result"
    write_sizes "$dir" "$name" "$top"
    prune_levels "$dir" "$top"
}

retry_allowed() {
    local -a res
    read -r -a res <"$1"
    case "${res[1]}" in
        size) [ "$SIZE_LIMIT" -gt "${res[5]}" ] ;;
        time | celltime) [ "$CELL_SECONDS" -gt "${res[6]}" ] ;;
        *) return 1 ;;
    esac
}

cell() {
    local p=$1 q=$2 m=$3
    local name="p${p}_q${q}_m${m}"
    local dir="$WORK/$name"
    if [ -f "$dir/result" ]; then
        [ "$(cut -d' ' -f1 "$dir/result")" = decided ] && return 0
        retry_allowed "$dir/result" || return 3
        rm -f "$dir/result"
        log "cell $p $q $m resumed with SIZE_LIMIT=$SIZE_LIMIT CELL_SECONDS=$CELL_SECONDS"
    fi
    mkdir -p "$dir"
    if [ ! -f "$dir/1.count" ]; then
        echo "@" >"$dir/1.g6"
        echo 1 >"$dir/1.count"
        echo "- 0" >"$dir/1.meta"
    fi
    local spent
    spent=$(cat "$dir/seconds" 2>/dev/null || echo 0)
    while :; do
        local top count
        top=$(highest_level "$dir")
        count=$(cat "$dir/$top.count")
        if [ "$count" -eq 0 ]; then
            local ecount
            ecount=$(wc -l <"$dir/$((top - 1)).g6")
            cp "$dir/$((top - 1)).g6" "$OUT/extremal/$name.g6"
            echo "decided $top $ecount" >"$dir/result"
            write_sizes "$dir" "$name" "$top"
            prune_levels "$dir" "$((top - 1))"
            log "cell $p $q $m decided N=$top extremal=$ecount"
            return 0
        fi
        if [ "$count" -gt "$SIZE_LIMIT" ]; then
            mark_undecided "$dir" "$name" size "$top" "$count" "$((top + 1))"
            log "cell $p $q $m undecided (size) at n=$top with $count graphs"
            return 3
        fi
        if [ "$top" -ge 64 ]; then
            mark_undecided "$dir" "$name" 64vertices "$top" "$count" "$((top + 1))"
            log "cell $p $q $m undecided: nonempty level at 64 vertices"
            return 3
        fi
        if [ "$spent" -ge "$CELL_SECONDS" ]; then
            mark_undecided "$dir" "$name" celltime "$top" "$count" "$((top + 1))"
            log "cell $p $q $m undecided (cell time ${spent}s) at n=$top with $count graphs"
            return 3
        fi
        local left_budget
        left_budget=$((BUDGET_SECONDS - $(elapsed)))
        if [ "$left_budget" -le 5 ]; then
            write_sizes "$dir" "$name" "$top"
            log "cell $p $q $m paused at n=$top: budget used"
            return 4
        fi
        local free_gb
        free_gb=$(df --output=avail -B1G "$WORK" | tail -n 1 | tr -d ' ')
        if [ "$free_gb" -lt "$MIN_FREE_GB" ]; then
            log "FAILURE: only ${free_gb} GB free on disk"
            exit 1
        fi
        local limit=$LEVEL_SECONDS by_budget=0
        [ $((CELL_SECONDS - spent)) -lt "$limit" ] && limit=$((CELL_SECONDS - spent))
        if [ "$left_budget" -lt "$limit" ]; then
            limit=$left_budget
            by_budget=1
        fi
        local n=$((top + 1)) mode t0 t1 code=0 newcount
        mode=$("$GEN" choose "$dir/$top.g6" | cut -d' ' -f1)
        t0=$(date +%s)
        newcount=$(./level.sh "$GEN" "$p" "$q" "$m" "$mode" "$dir" "$n" "$PROCS" "$PARANOID" "$limit" \
            "$(((SIZE_LIMIT + PROCS - 1) / PROCS))") || code=$?
        t1=$(date +%s)
        spent=$((spent + t1 - t0))
        echo "$spent" >"$dir/seconds"
        if [ "$code" -eq 124 ] && [ "$by_budget" -eq 1 ]; then
            write_sizes "$dir" "$name" "$top"
            log "cell $p $q $m paused during n=$n: budget used"
            return 4
        fi
        if [ "$code" -eq 124 ]; then
            mark_undecided "$dir" "$name" time "$top" "$count" "$((top + 1))"
            log "cell $p $q $m undecided (time at n=$n, limit ${limit}s) with $count graphs on $top vertices"
            return 3
        fi
        if [ "$code" -eq 125 ]; then
            mark_undecided "$dir" "$name" size "$top" "$count" "$((top + 2))"
            log "cell $p $q $m undecided (level n=$n passed the size limit) with $count graphs on $top vertices"
            return 3
        fi
        if [ "$code" -ne 0 ]; then
            log "FAILURE in cell $p $q $m at n=$n (exit $code)"
            exit 1
        fi
        echo "$newcount" >"$dir/$n.count"
        echo "$mode $((t1 - t0))" >"$dir/$n.meta"
        rm -f "$dir/$((n - 2)).g6"
    done
}

write_table() {
    local table="$OUT/table.txt" undecided="$OUT/undecided.txt"
    : >"$table.tmp"
    : >"$undecided.tmp"
    for p in $PLIST; do
        local qmax=$(((p - 1) * (p - 2) / 2 + 1))
        for ((q = 3; q <= qmax; q++)); do
            for ((m = 2; m <= MMAX; m++)); do
                local name="p${p}_q${q}_m${m}" res
                local dir="$WORK/$name"
                [ -d "$dir" ] || continue
                if [ ! -f "$dir/result" ]; then
                    local top
                    top=$(highest_level "$dir")
                    echo "$p $q $m reason=budget largest_complete_level=$top graphs_there=$(cat "$dir/$top.count") N>=$((top + 1))" >>"$undecided.tmp"
                    continue
                fi
                read -r -a res <"$dir/result"
                if [ "${res[0]}" = decided ]; then
                    echo "$p $q $m ${res[1]} ${res[2]} $(head -n 1 "$OUT/extremal/$name.g6")" >>"$table.tmp"
                else
                    echo "$p $q $m reason=${res[1]} largest_complete_level=${res[2]} graphs_there=${res[3]} N>=${res[4]}" >>"$undecided.tmp"
                fi
            done
        done
    done
    mv "$table.tmp" "$table"
    mv "$undecided.tmp" "$undecided"
}

log "start: PROCS=$PROCS PASSES=$PASSES LEVEL_SECONDS=$LEVEL_SECONDS BUDGET_SECONDS=$BUDGET_SECONDS"
stopped=0
for pass in $PASSES; do
    IFS=: read -r SIZE_LIMIT CELL_SECONDS PASS_MMAX <<<"$pass"
    [ -n "$PASS_MMAX" ] || PASS_MMAX=$MMAX
    [ "$PASS_MMAX" -le "$MMAX" ] || PASS_MMAX=$MMAX
    log "pass with SIZE_LIMIT=$SIZE_LIMIT CELL_SECONDS=$CELL_SECONDS m<=$PASS_MMAX"
    declare -A active=()
    for p in $PLIST; do
        for ((q = 3; q <= (p - 1) * (p - 2) / 2 + 1; q++)); do
            active["$p $q"]=1
            if [ -n "$PAIRS" ] && [[ " $PAIRS " != *" $p:$q "* ]]; then active["$p $q"]=0; fi
        done
    done
    for ((m = 2; m <= PASS_MMAX; m++)); do
        for p in $PLIST; do
            for ((q = 3; q <= (p - 1) * (p - 2) / 2 + 1; q++)); do
                [ "${active["$p $q"]}" -eq 1 ] || continue
                rc=0
                cell "$p" "$q" "$m" || rc=$?
                if [ "$rc" -eq 3 ]; then
                    active["$p $q"]=0
                elif [ "$rc" -eq 4 ]; then
                    stopped=1
                    break 4
                elif [ "$rc" -ne 0 ]; then
                    log "FAILURE: cell returned $rc"
                    exit 1
                fi
            done
        done
    done
done
write_table
log "table written: $(wc -l <"$OUT/table.txt") decided cells, $(wc -l <"$OUT/undecided.txt") undecided"
if ! python3 check.py "$OUT" >"$OUT/check.txt"; then
    log "FAILURE: check.py reported problems (see $OUT/check.txt)"
    exit 1
fi
log "check.py: $(tail -n 1 "$OUT/check.txt")"
[ "$stopped" -eq 1 ] && log "stopped because the time budget was used; rerun to continue"
exit 0
