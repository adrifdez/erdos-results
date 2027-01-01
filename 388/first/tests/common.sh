set -euo pipefail
here="$(cd "$(dirname "${BASH_SOURCE[0]}")" && pwd)"
root="$(cd "$here/.." && pwd)"
src="$root/src"
work="${WORK:-$root/tests/work}"
out="$root/tests/out"
mkdir -p "$work" "$out"
export THREADS="${THREADS:-4}"
cores="${CORES:-0-3}"

pin() {
    nice -n 19 taskset -c "$cores" "$@"
}

build() {
    local name="$1"
    shift
    pin g++ -O2 -std=c++17 -mavx2 -mfma -mbmi -mpopcnt -ffp-contract=off -Wall -Wextra "$@" \
        -o "$work/$name" "$src/search.cpp" -lgmpxx -lgmp
}

params() {
    local name="$1"
    shift
    python3 "$src/runge.py" "$@" --out "$work/$name.params" --proof "$work/$name.proof" > "$work/$name.runge.log"
}

search() {
    local binary="$1" name="$2" mode="$3"
    rm -rf "${work:?}/$name"
    local status=0
    pin "$work/$binary" search "$work/$name.params" "$work/$name" "$mode" 2> "$work/$name.log" || status=$?
    python3 "$src/summary.py" "$work/$name.params" "$work/$name" "$work/$name.summary.txt" > /dev/null || true
    return $status
}

verdict() {
    local label="$1" condition="$2"
    if [ "$condition" = 1 ]; then
        echo "PASS $label"
    else
        echo "FAIL $label"
    fi
}

summary_line() {
    grep -E "$2" "$work/$1.summary.txt" | head -n 1
}

has_hit() {
    grep -qE "^  hit ell=$2 X=$3 " "$work/$1.summary.txt"
}
