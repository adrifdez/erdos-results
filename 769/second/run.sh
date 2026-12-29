#!/usr/bin/env bash
set -euo pipefail
cd "$(dirname "$0")"

THREADS="${THREADS:-8}"
CXX="${CXX:-g++}"

build() {
    if [[ ! -x dp || dp.cpp -nt dp ]]; then
        "$CXX" -O3 -march=native -fopenmp -std=c++17 -Wall -Wextra -o dp dp.cpp
    fi
    if [[ ! -x check || check.cpp -nt check ]]; then
        "$CXX" -O3 -march=native -std=c++17 -Wall -Wextra -o check check.cpp
    fi
    if [[ ! -x refill || refill.cpp -nt refill ]]; then
        "$CXX" -O3 -march=native -std=c++17 -Wall -Wextra -o refill refill.cpp
    fi
}

solve() {
    local dir="$1" n="$2" side="$3"
    shift 3
    if [[ -f "$dir/verified" ]]; then
        echo "skip $dir (already verified)"
        return
    fi
    mkdir -p "$dir"
    rm -f "$dir"/r*.txt "$dir"/summary.txt
    /usr/bin/time -f "%e s wall, %M KB peak" -o "$dir/cost.txt" \
        ./dp "$n" "$side" "$dir" --threads "$THREADS" "$@" | tee "$dir/dp.log"
    ./check "$dir" "$n" > "$dir/check.log"
    tail -n 1 "$dir/check.log"
    if [[ "$n" -le 5 ]]; then
        python3 check.py "$dir" "$n" 300000 > "$dir/check_py.log"
        tail -n 1 "$dir/check_py.log"
    fi
    touch "$dir/verified"
}

controls() {
    local dir="$1" n="$2" target="$3"
    local worst
    worst=$(sort -k2,2n "$dir/summary.txt" | tail -n 1 | cut -d' ' -f1)
    rm -rf "$target"
    python3 controls.py "$dir/r$worst.txt" "$n" "$worst" "$target"
    local bad=0
    while read -r name residue expect; do
        local verdicts=""
        local checkers=("./check --file $target/$name $n $residue")
        if [[ "$n" -le 5 ]]; then
            checkers+=("python3 check.py --file $target/$name $n $residue 300000")
        fi
        for cmd in "${checkers[@]}"; do
            if $cmd > /dev/null; then got=pass; else got=fail; fi
            verdicts+=" $got"
            if [[ "$got" != "$expect" ]]; then bad=1; fi
        done
        echo "control n=$n $name expected=$expect got:$verdicts"
    done < "$target/manifest.txt"
    return $bad
}

improve() {
    local dir="$1" n="$2" source="$3"
    shift 3
    if [[ -f "$dir/verified" ]]; then
        echo "skip $dir (already verified)"
        return
    fi
    /usr/bin/time -f "%e s wall, %M KB peak" -o "$dir.cost.txt" \
        python3 improve.py --n "$n" --source "$source" --target "$dir" --jobs "$THREADS" "$@"
    mv "$dir.cost.txt" "$dir/cost.txt"
    ./check "$dir" "$n" > "$dir/check.log"
    tail -n 1 "$dir/check.log"
    if [[ "$n" -le 5 ]]; then
        python3 check.py "$dir" "$n" 300000 > "$dir/check_py.log"
        tail -n 1 "$dir/check_py.log"
    fi
    touch "$dir/verified"
}

build

solve out/guillotine/n4 4 24
solve out/guillotine/n5 5 30
solve out/guillotine/n6 6 28

solve out/dp/n4 4 20 --pinwheel 20 --cyclic 12
solve out/dp/n5 5 20 --pinwheel 20 --cyclic 12
solve out/dp/n6 6 28 --pinwheel 14 --cyclic 10

improve out/n4 4 out/dp/n4 --rounds 2 --max-grid-side 16 --budget 300 --tries 20
improve out/n5 5 out/dp/n5 --rounds 3 --max-grid-side 12 --budget 300 --tries 30
improve out/n6 6 out/dp/n6 --rounds 8 --max-grid-side 16 --budget 40 --tries 2

mkdir -p out/controls
controls out/n4 4 out/controls/n4 | tee out/controls/n4.log.tmp
controls out/n5 5 out/controls/n5 | tee out/controls/n5.log.tmp
controls out/n6 6 out/controls/n6 | tee out/controls/n6.log.tmp
cat out/controls/n4.log.tmp out/controls/n5.log.tmp out/controls/n6.log.tmp > out/controls/controls.log
rm -f out/controls/*.log.tmp
if grep -q "expected=pass got:.*fail\|expected=fail got:.*pass" out/controls/controls.log; then
    echo "CONTROLS FAILED"
    exit 1
fi

for n in 4 5 6; do
    echo "guillotine n=$n: $(tail -n 1 out/guillotine/n$n/check.log)"
    echo "dp         n=$n: $(tail -n 1 out/dp/n$n/check.log)"
    echo "final      n=$n: $(tail -n 1 out/n$n/check.log)"
done
echo "ALL OK"
