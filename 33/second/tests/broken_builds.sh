#!/bin/bash
set -u
here=$(cd "$(dirname "$0")" && pwd)
src=$1
known=$2
witnesses=$3
threads=$4
build=$5
log=$6
kmax=${BROKEN_KMAX:-22}
brute_n=${BROKEN_BRUTE_N:-40}
mkdir -p "$build"
gcc -O2 -o "$build/brute" "$src/brute.c"
: > "$log"

variants=(
    "dual_bound_off_by_one|if (sum > limit) return true;|if (sum >= limit) return true;"
    "capacity_bound_off_by_one|if (need <= 0) return false;|if (need < 0) return false;"
    "candidate_d_equals_u_skipped|for (int j = 0; j < c; j++) {\n        int d = cd[j];\n        cx.path|for (int j = 0; j < c - 1; j++) {\n        int d = cd[j];\n        cx.path"
    "cache_monotonicity_reversed|hit = e.r >= r;|hit = e.r <= r;"
    "child_test_off_by_one|wt.S - (int64_t)wt.w[d] > wt.topBelow|wt.S - (int64_t)wt.w[d] >= wt.topBelow"
    "weighted_bound_5_percent_too_strong|if (S > T) return true;|if (S > T - T / 20) return true;"
    "last_piece_dropped|for (const Piece& s : level) pieces.push_back(s);|for (size_t i = 0; i + 1 < level.size(); i++) pieces.push_back(level[i]);"
    "checker_tests_point_zero_only|if (!ok) return false;\n    }\n    return true;|if (!ok && x == 0) return false;\n    }\n    return true;"
)

for entry in "${variants[@]}"; do
    name=${entry%%|*}
    rest=${entry#*|}
    old=${rest%%|*}
    new=${rest#*|}
    dir="$build/$name"
    mkdir -p "$dir"
    python3 - "$src/sq2.cpp" "$dir/sq2.cpp" "$old" "$new" <<'PY'
import sys
source, target, old, new = sys.argv[1:5]
old = old.replace("\\n", "\n")
new = new.replace("\\n", "\n")
text = open(source).read()
count = text.count(old)
if count == 0:
    sys.exit("pattern not found")
open(target, "w").write(text.replace(old, new))
print(f"replaced {count} occurrence(s)")
PY
    if [ $? -ne 0 ] || cmp -s "$src/sq2.cpp" "$dir/sq2.cpp"; then
        echo "$name: PATCH NOT APPLIED" | tee -a "$log"
        continue
    fi
    diff "$src/sq2.cpp" "$dir/sq2.cpp" > "$dir/patch.diff"
    if ! g++ -O3 -march=native -std=c++17 -pthread -o "$dir/sq2" "$dir/sq2.cpp" 2> "$dir/compile.err"; then
        echo "$name: DOES NOT COMPILE" | tee -a "$log"
        continue
    fi
    verdicts=""
    if ! g++ -O2 -std=c++17 -pthread -DSQ2_SOURCE="\"$dir/sq2.cpp\"" -o "$dir/unit_test" "$here/unit_test.cpp" 2> "$dir/unit.err" \
        || ! "$dir/unit_test" > "$dir/unit.out" 2>&1; then
        verdicts="$verdicts\n    unit test: FAILS ($(tail -1 "$dir/unit.out" 2>/dev/null))"
    else
        verdicts="$verdicts\n    unit test: passes"
    fi
    if ! bash "$here/brute_control.sh" "$dir/sq2" "$build/brute" "$brute_n" "$dir/brute.log" > "$dir/brute.out" 2>&1; then
        verdicts="$verdicts\n    brute-force control: FAILS ($(grep -c MISMATCH "$dir/brute.log") mismatches; first: $(grep -m1 MISMATCH "$dir/brute.log"))"
    else
        verdicts="$verdicts\n    brute-force control: passes"
    fi
    if ! bash "$here/witness_control.sh" "$dir/sq2" "$src/check.py" "$witnesses" "$dir/witness.log" > "$dir/witness.out" 2>&1; then
        verdicts="$verdicts\n    witness control: FAILS ($(grep -c ' FAIL' "$dir/witness.log") lines; first: $(grep -m1 ' FAIL' "$dir/witness.log"))"
    else
        verdicts="$verdicts\n    witness control: passes"
    fi
    if ! SPLIT=8 CACHEBITS=20 bash "$here/known_control.sh" "$dir/sq2" "$src/summary.py" "$known" 1 "$kmax" "$threads" "$dir/work" "$dir/known.log" > "$dir/known.out" 2>&1; then
        verdicts="$verdicts\n    known-values control k<=$kmax: FAILS ($(grep -c ' FAIL ' "$dir/known.log") runs; first: $(grep -m1 ' FAIL ' "$dir/known.log" | cut -c1-160))"
    else
        verdicts="$verdicts\n    known-values control k<=$kmax: passes"
    fi
    if echo -e "$verdicts" | grep -q "control.*FAILS"; then
        echo "$name: CAUGHT" | tee -a "$log"
    else
        echo "$name: NOT CAUGHT by the end-to-end controls" | tee -a "$log"
    fi
    echo -e "${verdicts#\\n}" | tee -a "$log"
    echo "    patch: $(grep '^>' "$dir/patch.diff" | head -2 | tr '\n' ' ')" >> "$log"
done
