#!/bin/bash
set -u
HERE=$(cd "$(dirname "$0")" && pwd)
PROG=${PROG:-$HERE/p352}
CHECK=${CHECK:-$HERE/check352}
TAMPER=${TAMPER:-$HERE/tamper.py}
N=${N:-20}
THREADS=${THREADS:-8}
WORK=${WORK:-$HERE/controls_N$N}
rm -rf "$WORK"
mkdir -p "$WORK"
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

"$PROG" "$N" 1 full "$THREADS" "$WORK/full" > "$WORK/full.log"
"$PROG" "$N" 1 compact "$THREADS" "$WORK/compact" > "$WORK/compact.log"
F=$(awk '$1=="f"{print $2}' "$WORK/full/result.txt")
read -r BX BY HIGH <<< "$(python3 -I - "$WORK/full/result.txt" "$N" <<'EOF'
import sys
rows = dict(line.split(maxsplit=1) for line in open(sys.argv[1]) if line.strip())
n = int(sys.argv[2])
nums = list(map(int, rows["witness"].split()))[1:]
pts = list(zip(nums[0::2], nums[1::2]))
b = pts[1]
third = pts[2] if len(pts) > 2 else None
high = third is not None and abs(b[0] * third[1] - b[1] * third[0]) > 2 * n
print(b[0], b[1], f"{third[0]},{third[1]}" if high else "L")
EOF
)"
echo "N=$N f=$F witness branch B=($BX,$BY) branch=$HIGH"

check() { "$CHECK" "$1/result.txt" "$1/parts" "$THREADS" 2>&1 | tail -1; }

clone() {
  rm -rf "$WORK/$2"
  cp -r "$WORK/$1" "$WORK/$2"
}

tamper_case() {
  local dir=$1 op=$2 extra=${3:-} tag=${4:-${BX}_${BY}}
  local base="$WORK/$dir/parts"
  zstd -dcq "$base/L_$tag.zst" "$base/H_$tag.zst" > "$WORK/$dir/raw"
  python3 -I "$TAMPER" "$op" "$WORK/$dir/raw" "$WORK/$dir/raw.new" $extra > "$WORK/$dir/tamper.log"
  zstd -q -f -c "$WORK/$dir/raw.new" > "$base/L_$tag.zst"
  printf '' | zstd -q -c > "$base/H_$tag.zst"
  rm -f "$WORK/$dir/raw" "$WORK/$dir/raw.new"
}

edit_result() {
  python3 -I - "$WORK/$1/result.txt" "$2" "$N" <<'EOF'
import sys
path, op, n = sys.argv[1], sys.argv[2], int(sys.argv[3])
lines = open(path).read().splitlines()
rows = [line.split() for line in lines]
f_row = next(r for r in rows if r[0] == "f")
w_row = next(r for r in rows if r[0] == "witness")
nums = list(map(int, w_row[1:]))[1:]
pts = list(zip(nums[0::2], nums[1::2]))
f = int(f_row[1])
if op == "plus-point":
    taken = set(pts)
    extra = next((x + dx, y + dy) for (x, y) in pts for dx in (1, 0, -1) for dy in (1, 0, -1) if (x + dx, y + dy) not in taken)
    pts.append(extra)
    f += 1
elif op == "bad-triple":
    x, y = pts[-1]
    pts[-1] = (x + n, y)
elif op == "claim-minus-one":
    pts.pop()
    f -= 1
f_row[1:] = [str(f)]
w_row[1:] = [str(len(pts))] + [str(c) for p in pts for c in p]
open(path, "w").write("\n".join(" ".join(r) for r in rows) + "\n")
EOF
}

report "intact full certificate" "VERIFIED N=$N f=$F" "$(check "$WORK/full")"
report "intact compact certificate" "VERIFIED N=$N f=$F" "$(check "$WORK/compact")"

clone full plus_point
edit_result plus_point plus-point
report "witness with one point too many" "is not N-avoiding" "$(check "$WORK/plus_point")"

clone full bad_triple
edit_result bad_triple bad-triple
report "witness with one bad triple" "is not N-avoiding" "$(check "$WORK/bad_triple")"

clone full claim_minus_one
edit_result claim_minus_one claim-minus-one
report "claimed f-1 with a witness of f-1 points" "certificates give f <= $F but f = $((F - 1)) is claimed" "$(check "$WORK/claim_minus_one")"

clone full lower_t
tamper_case lower_t lower-t "$HIGH"
report "certificate claiming no set of size f in the witness branch" "B=($BX,$BY): " "$(check "$WORK/lower_t")"

clone compact lower_t_compact
tamper_case lower_t_compact lower-t "$HIGH"
report "compact certificate claiming no set of size f in the witness branch" "B=($BX,$BY): " "$(check "$WORK/lower_t_compact")"

clone full colour
tamper_case colour merge-colour
report "certificate with one colour changed" "same colour pair compatible" "$(check "$WORK/colour")"

clone full drop_branch
tamper_case drop_branch drop-first-high "" "$((N - 1))_0"
report "certificate with a branch removed" "B=($((N - 1)),0): branch header mismatch" "$(check "$WORK/drop_branch")"

clone full truncated
tamper_case truncated truncate
report "truncated certificate" "unexpected end of certificate stream" "$(check "$WORK/truncated")"

clone compact truncated_compact
tamper_case truncated_compact truncate
report "truncated compact certificate" "unexpected end of certificate stream" "$(check "$WORK/truncated_compact")"

clone full missing_case
rm -f "$WORK/missing_case/parts/H_${BX}_${BY}.zst"
report "certificate with a diameter case removed" "missing certificate file" "$(check "$WORK/missing_case")"

out=$("$PROG" "$N" $((F - 1)) full "$THREADS" "$WORK/prove_minus_one" stop-on-find 2>&1)
code=$?
report "prover asked to certify f <= f-1 finds a set instead (exit $code)" "FOUND size=$F" "$out"

echo "controls passed: $passed, failed: $failed"
[ "$failed" -eq 0 ]
