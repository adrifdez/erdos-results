#!/usr/bin/env bash
set -uo pipefail
source_folder="$1"
tools="$2"
[ -s "$source_folder/s12/N40_k6.sets" ] || { echo "no certificates for s=12 in $source_folder" >&2; exit 2; }
[ -x "$tools/drat-trim/drat-trim" ] || { echo "no drat-trim in $tools" >&2; exit 2; }
work="$(mktemp -d -p .)"
trap 'rm -rf "$work"' EXIT
wrong() {
  echo "$1"
  touch "$work/wrong"
}
expect_failure() {
  local name="$1" reason="$2"
  shift 2
  if python3 check.py "$@" > "$work/$name.out" 2>&1; then
    wrong "$name: ACCEPTED (wrong)"
  elif grep -qE "$reason" "$work/$name.out"; then
    echo "$name: rejected for the expected reason"
  else
    wrong "$name: rejected for another reason: $(tail -n 1 "$work/$name.out" | cut -c1-120)"
  fi
}
expect_success() {
  local name="$1"
  shift
  if python3 check.py "$@" > "$work/$name.out" 2>&1; then
    echo "$name: accepted"
  else
    wrong "$name: REJECTED (wrong)"
  fi
}
damaged=(false_claim fewer_sets broken_chain bad_set twin_steps empty)
for name in "${damaged[@]}"; do
  mkdir -p "$work/$name"
  cp -r "$source_folder/s12" "$work/$name/"
done
awk '{ok = 1; for (i = 1; i <= NF; i++) if ($i > 39) ok = 0; if (ok) print}' "$source_folder/s12/N40_k6.sets" > "$work/false_claim/s12/N39_k6.sets"
rm "$work/false_claim/s12/N40_k6.sets"
head -n 200 "$source_folder/s12/N40_k6.sets" > "$work/fewer_sets/s12/N40_k6.sets"
rm "$work/broken_chain/s12/N33_k4.sets"
sed -i '1s/^[0-9]* //' "$work/bad_set/s12/N28_k3.sets"
cp "$source_folder/s12/N37_k5.sets" "$work/twin_steps/s12/N38_k5.sets"
rm "$work"/empty/s12/*
for name in "${damaged[@]}"; do
  diff -rq "$source_folder/s12" "$work/$name/s12" > /dev/null && echo "$name: control is not damaged" && exit 2
done
expect_success intact "$source_folder" 12 "$tools" 40 7 &
expect_failure false_claim '"N": 39, "k": 6, "verdict": "solver returned 10"' "$work/false_claim" 12 "$tools" 40 7 &
expect_failure fewer_sets '"N": 40, "k": 6, "verdict": "solver returned 10"' "$work/fewer_sets" 12 "$tools" 40 7 &
expect_failure broken_chain 'ValueError: gap in chain' "$work/broken_chain" 12 "$tools" 40 7 &
expect_failure bad_set 'ValueError: bad set in' "$work/bad_set" 12 "$tools" 40 7 &
expect_failure twin_steps 'ValueError: two files for k=5' "$work/twin_steps" 12 "$tools" 40 7 &
expect_failure empty '"reached": 0, "failures": 0, "accepted": false' "$work/empty" 12 "$tools" 40 7 &
expect_failure higher_goal '"reached": 2, "failures": 0, "accepted": false' "$source_folder" 17 "$tools" 40 3 &
wait
[ ! -e "$work/wrong" ]
