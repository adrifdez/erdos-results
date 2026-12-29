#!/bin/bash
set -u
cd "$(dirname "$0")"
THREADS=${THREADS:-4}
WORK=${WORK:-controls_work}
rm -rf "$WORK"
mkdir -p "$WORK"
if [ ! -x f352b ] || [ f352b.cpp -nt f352b ]; then
    g++ -O2 -march=native -std=c++17 -o f352b f352b.cpp -lpthread || exit 1
fi
passed=0
failed=0

report() {
    local name=$1 expected=$2 output=$3
    if [[ "$output" == *"$expected"* ]]; then
        echo "PASS  $name  -> $output"
        passed=$((passed + 1))
    else
        echo "FAIL  $name  expected [$expected] got [$output]"
        failed=$((failed + 1))
    fi
}

for N in 26 40 47; do
    F=$(awk '{print $2}' "results/$N.txt")
    out=$(./f352b "$N" --threads "$THREADS" --above $((F - 1)) 2> /dev/null)
    report "N=$N search above f-1=$((F - 1)) finds a set of size f" "$N $F " "$(echo "$out" | cut -c1-40)"
    echo "$out" > "$WORK/above_$N.txt"
    report "N=$N set found above f-1 passes check.py" "$N $F ok" "$(python3 -I check.py "$WORK/above_$N.txt")"
    out=$(./f352b "$N" --threads "$THREADS" --above "$F" 2> /dev/null)
    report "N=$N search above f=$F finds nothing" "$N none_above $F" "$out"
done

python3 -I - results/40.txt "$WORK" <<'EOF'
import sys
fields = open(sys.argv[1]).read().split()
n, size, pts = fields[0], int(fields[1]), fields[2:]
work = sys.argv[2]
def write(name, points, claimed):
    open(f"{work}/{name}.txt", "w").write(f"{n} {claimed} {' '.join(points)}\n")
write("duplicate", pts[:-1] + [pts[0]], size)
write("far", pts + ["100,100"], size + 1)
x, y = map(int, pts[-1].split(","))
write("moved", pts[:-1] + [f"{x + 40},{y}"], size)
write("short", pts[:-1], size)
coords = {tuple(map(int, p.split(","))) for p in pts}
xs = [c[0] for c in coords]
ys = [c[1] for c in coords]
lines = []
for a in range(min(xs) - 1, max(xs) + 2):
    for b in range(min(ys) - 1, max(ys) + 2):
        if (a, b) not in coords:
            lines.append(f"{n} {size + 1} {' '.join(pts + [f'{a},{b}'])}")
open(f"{work}/extensions.txt", "w").write("\n".join(lines) + "\n")
EOF

report "witness with a repeated point" "40 82 FAIL" "$(python3 -I check.py "$WORK/duplicate.txt")"
report "witness with a far point added" "40 83 FAIL" "$(python3 -I check.py "$WORK/far.txt")"
report "witness with a point moved away" "40 82 FAIL" "$(python3 -I check.py "$WORK/moved.txt")"
report "witness one point short of its claimed size" "40 82 FAIL" "$(python3 -I check.py "$WORK/short.txt")"
ext_total=$(wc -l < "$WORK/extensions.txt")
ext_fail=$(python3 -I check.py "$WORK/extensions.txt" | grep -c FAIL)
report "every one-point extension of the N=40 witness inside its enlarged box is rejected" "$ext_total of $ext_total" "$ext_fail of $ext_total"
for N in 30 65 100; do
    report "self-test of the forbidden-triple table, N=$N" "selftest N=$N mismatches=0" "$(./f352b "$N" --selftest 2>&1 | tail -1)"
done

echo "controls passed: $passed, failed: $failed"
[ "$failed" -eq 0 ]
