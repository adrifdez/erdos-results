#!/bin/bash
set -u
here="$(cd "$(dirname "$0")" && pwd)"
level="${1:-quick}"
threads="${THREADS:-8}"
bin="${SQCOVER:-$here/sqcover}"
brute="${BRUTE:-$here/brute}"
summary="$here/summary.py"
known="$here/known_values.txt"
witnesses="$here/witnesses.txt"
work="${CONTROL_WORK:-$here/control_work}"
limit="${CONTROL_TIMEOUT:-900}"
rm -rf "$work"
mkdir -p "$work"
failures=0

pass() { echo "PASS $*"; }
fail() { echo "FAIL $*"; failures=$((failures + 1)); }

case "$level" in
  quick) brute_max=40; solve_max=20; parallel_max=0 ;;
  target) brute_max=40; solve_max=22; parallel_max=24 ;;
  full) brute_max=40; solve_max=22; parallel_max=27 ;;
  *) echo "usage: controls.sh quick|target|full"; exit 2 ;;
esac

control_brute() {
  timeout "$limit" "$brute" "$brute_max" > "$work/brute.txt" || { fail "brute force program did not finish"; return; }
  timeout "$limit" "$bin" qtable "$brute_max" > "$work/qtable.txt" || { fail "qtable did not finish"; return; }
  local lines_b lines_q
  lines_b=$(wc -l < "$work/brute.txt")
  lines_q=$(wc -l < "$work/qtable.txt")
  if [ "$lines_b" -ne $((brute_max + 1)) ] || [ "$lines_q" -ne $((brute_max + 1)) ]; then
    fail "q table length brute=$lines_b program=$lines_q"
    return
  fi
  local diffs
  diffs=$(paste -d' ' "$work/brute.txt" "$work/qtable.txt" | awk '$2 != $6 || $3 != $7 { print "N=" $2 " brute=" $3 " program=" $7 }')
  if [ -n "$diffs" ]; then
    fail "q(N) differs from brute force: $(echo "$diffs" | head -3 | tr '\n' ' ')"
    return
  fi
  local bad=0 n q set
  while read -r _ n q set; do
    python3 "$summary" check "$n" "$q" "$set" > /dev/null || bad=1
  done < <(cat "$work/brute.txt" "$work/qtable.txt")
  [ "$bad" -eq 0 ] || { fail "a set reported for the q table does not cover"; return; }
  pass "q(N) for N=0..$brute_max equals brute force: $(awk '{printf "%s%s", (NR>1?",":""), $3}' "$work/qtable.txt")"
}

solve_single() {
  local n=$1 k=$2
  timeout "$limit" "$bin" solve "$n" "$k"
}

solve_parallel() {
  local n=$1 k=$2 tag=$3
  local m="$work/m_${tag}.txt" p="$work/p_${tag}"
  timeout "$limit" "$bin" split "$n" "$k" 10 "$m" > /dev/null || return 1
  timeout "$limit" "$bin" run "$m" "$p" "$threads" 2> "$work/run_${tag}.log" || return 1
  python3 "$summary" "$m" "$p" | tail -1
}

control_known() {
  local k a kmax=$solve_max
  [ "$parallel_max" -gt "$kmax" ] && kmax=$parallel_max
  while read -r k a; do
    case "$k" in \#*) continue ;; esac
    [ "$k" -le "$kmax" ] || continue
    local yes no
    if [ "$k" -le "$solve_max" ]; then
      yes=$(solve_single "$a" "$k")
      no=$(solve_single $((a + 1)) "$k")
    else
      yes=$(solve_parallel "$a" "$k" "yes$k")
      no=$(solve_parallel $((a + 1)) "$k" "no$k")
    fi
    local set
    set=$(echo "$yes" | awk '$4 == "COVERS" { print $5 }')
    if [ -z "$set" ]; then
      fail "k=$k: no covering set of size $k found for [0,$a]: $yes"
      continue
    fi
    if ! python3 "$summary" check "$a" "$k" "$set" > /dev/null || ! "$bin" check "$a" "$k" "$set" > /dev/null; then
      fail "k=$k: reported set does not cover [0,$a]"
      continue
    fi
    if ! echo "$no" | grep -q " INFEASIBLE "; then
      fail "k=$k: [0,$((a + 1))] not proved infeasible: $no"
      continue
    fi
    pass "k=$k a(k)=$a covers with $set; N=$((a + 1)) $(echo "$no" | grep -o 'nodes=[0-9]*')"
  done < "$known"
}

control_witnesses() {
  local k n set shorter
  while read -r k n set; do
    if "$bin" check "$n" "$k" "$set" > /dev/null && python3 "$summary" check "$n" "$k" "$set" > /dev/null; then
      pass "witness k=$k N=$n accepted by both checkers"
    else
      fail "witness k=$k N=$n rejected"
    fi
    shorter=${set%,*}
    if "$bin" check "$n" "$k" "$shorter" > /dev/null || python3 "$summary" check "$n" "$k" "$shorter" > /dev/null; then
      fail "witness k=$k N=$n without its last element accepted"
    else
      pass "witness k=$k N=$n without its last element rejected by both checkers"
    fi
    if "$bin" check $((n + 1)) "$k" "$set" > /dev/null || python3 "$summary" check $((n + 1)) "$k" "$set" > /dev/null; then
      fail "witness k=$k accepted for N=$((n + 1))"
    else
      pass "witness k=$k rejected for N=$((n + 1)) by both checkers"
    fi
  done < "$witnesses"
}

control_split_invariance() {
  local n=161 k=21 reference depth result
  reference=$(solve_single $n $k | grep -o 'nodes=[0-9]*')
  for depth in 1 5 9 12; do
    local m="$work/inv_$depth.txt" p="$work/inv_p$depth"
    "$bin" split $n $k $depth "$m" > /dev/null
    "$bin" run "$m" "$p" "$threads" 2> /dev/null
    result=$(python3 "$summary" "$m" "$p" | tail -1)
    if [ "$result" = "RESULT k=$k N=$n INFEASIBLE $reference" ]; then
      pass "split depth $depth gives the single-thread tree: $result"
    else
      fail "split depth $depth: $result, single thread $reference"
    fi
  done
}

expect_summary() {
  local want="$1" m="$2" p="$3" what="$4" got
  got=$(python3 "$summary" "$m" "$p" 2>&1 | tail -1)
  case "$got" in
    "RESULT $want"* | "RESULT k="*" $want"*) pass "$what: $got" ;;
    *) fail "$what: expected $want, got $got" ;;
  esac
}

control_summary_tamper() {
  local n=161 k=21 base="$work/tamper"
  mkdir -p "$base"
  "$bin" split $n $k 12 "$base/m.txt" > /dev/null
  "$bin" run "$base/m.txt" "$base/p" "$threads" 2> /dev/null
  expect_summary INFEASIBLE "$base/m.txt" "$base/p" "intact manifest and pieces"
  cp -r "$base/p" "$base/p_missing"
  rm -f "$base/p_missing/p7.txt"
  expect_summary INCOMPLETE "$base/m.txt" "$base/p_missing" "one piece file deleted"
  awk '!/^PIECE id=5 /' "$base/m.txt" | awk '{ if ($1 == "END") { sub(/pieces=[0-9]+/, "pieces=" c); sub(/records=[0-9]+/, "records=" r) } else if (NR > 1) { r++; if ($1 == "PIECE") c++ } print }' > "$base/m_gap.txt"
  expect_summary INVALID "$base/m_gap.txt" "$base/p" "one piece record removed from the manifest"
  python3 - "$base/m.txt" "$base/m_keep.txt" <<'PY'
import sys
src, dst = sys.argv[1], sys.argv[2]
done = False
with open(src) as fh, open(dst, "w") as out:
    for line in fh:
        if not done and line.startswith("INTERNAL ") and " keep=" in line:
            head, _, rest = line.partition(" keep=")
            keep, _, tail = rest.partition(" ")
            items = keep.split(",")
            if len(items) >= 2:
                line = head + " keep=" + ",".join(items[:-1]) + " " + tail
                done = True
        out.write(line)
PY
  expect_summary INVALID "$base/m_keep.txt" "$base/p" "last candidate of one branching removed"
  python3 - "$base/m.txt" "$base/m_lp.txt" <<'PY'
import sys
src, dst = sys.argv[1], sys.argv[2]
done = False
with open(src) as fh, open(dst, "w") as out:
    for line in fh:
        if not done and line.startswith("CLOSED ") and "reason=lp" in line:
            head, _, rest = line.partition(" weights=")
            items = rest.strip().split(",")
            x, y = items[0].split(":")
            items[0] = f"{x}:{int(y) * 4 + 7}"
            line = head + " weights=" + ",".join(items) + "\n"
            done = True
        out.write(line)
PY
  expect_summary INVALID "$base/m_lp.txt" "$base/p" "one LP weight inflated"
  python3 - "$base/m.txt" "$base/m_dom.txt" <<'PY'
import sys
src, dst = sys.argv[1], sys.argv[2]
done = False
with open(src) as fh, open(dst, "w") as out:
    for line in fh:
        if not done and line.startswith("INTERNAL ") and " dom=-" not in line:
            head, _, rest = line.partition(" keep=")
            keep, _, tail = rest.partition(" dom=")
            dom = tail.strip().split(",")
            line = head + " keep=" + keep + "," + dom[0] + " dom=" + (",".join(dom[1:]) or "-") + "\n"
            done = True
        out.write(line)
PY
  expect_summary INVALID "$base/m_dom.txt" "$base/p" "dominated candidate moved into the branching without its child"
  local a=229 kk=26
  "$bin" split $a $kk 10 "$base/mc.txt" > /dev/null
  "$bin" run "$base/mc.txt" "$base/pc" "$threads" 2> /dev/null
  expect_summary COVERS "$base/mc.txt" "$base/pc" "k=$kk N=$a through pieces"
  cp -r "$base/pc" "$base/pc_bad"
  local f
  f=$(grep -l 'status=COVERS' "$base/pc_bad"/p*.txt | head -1)
  if [ -n "$f" ]; then
    sed -i -E 's/(cover=[0-9,]*),[0-9]+$/\1/' "$f"
    expect_summary INVALID "$base/mc.txt" "$base/pc_bad" "reported cover with its last element removed"
  else
    fail "no COVERS piece found for the cover tamper test"
  fi
}

echo "# controls level=$level threads=$threads binary=$(basename "$bin")"
control_brute
control_witnesses
control_known
if [ "$level" != quick ]; then
  control_split_invariance
  control_summary_tamper
fi
if [ "$failures" -eq 0 ]; then
  echo "CONTROLS PASSED level=$level"
  exit 0
fi
echo "CONTROLS FAILED level=$level failures=$failures"
exit 1
