#!/bin/bash
cd "$(dirname "$0")/.."
OUTB=tests/out/broken
mkdir -p $OUTB
export THREADS=${THREADS:-4}
run() {
  local flag=$1 control=$2
  local dir=$OUTB/$flag/$control
  rm -rf "$dir"; mkdir -p "$dir"
  case $control in
    sieve_small) BIN=build/s388_$flag OUT=$dir tests/sieve_small.sh > "$dir/stdout.txt" 2> "$dir/stderr.txt" ;;
    sieve_direct) BIN=build/s388_$flag OUT=$dir SKIP_SMALL=1 tests/sieve_direct.sh > "$dir/stdout.txt" 2> "$dir/stderr.txt" ;;
    lloop_reference) BIN=build/s388_$flag OUT=$dir tests/lloop_reference.sh > "$dir/stdout.txt" 2> "$dir/stderr.txt" ;;
    planted) BIN=build/s388_$flag OUT=$dir python3 tests/planted.py > "$dir/stdout.txt" 2> "$dir/stderr.txt" ;;
  esac
  local code=$?
  local fails
  fails=$(grep -c '^FAIL' "$dir/stdout.txt")
  local passes
  passes=$(grep -c '^PASS' "$dir/stdout.txt")
  if [ $code -ne 0 ]; then verdict=CAUGHT; else verdict=NOT_CAUGHT; fi
  echo "$verdict $flag by $control: exit $code, $fails FAIL lines, $passes PASS lines$(grep -m1 -h 'FATAL\|Error' "$dir/stderr.txt" | sed 's/^/, first error: /')"
  find "$dir" -mindepth 1 -maxdepth 1 -type d -exec rm -rf {} +
}
{
run BROKEN_WINDOW_STRICT planted
run BROKEN_WINDOW_STRICT lloop_reference
run BROKEN_NO_CORRECTION lloop_reference
run BROKEN_NO_CORRECTION planted
run BROKEN_LO_PLUS_ONE planted
run BROKEN_LO_PLUS_ONE lloop_reference
run BROKEN_TRUNC128 lloop_reference
run BROKEN_TRUNC128 planted
run BROKEN_PHASE sieve_small
run BROKEN_PHASE sieve_direct
run BROKEN_ZERO sieve_small
} | tee $OUTB/RESULTS.txt
