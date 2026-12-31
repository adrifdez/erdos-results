#!/bin/bash
set -euo pipefail
cd "$(dirname "$0")"
gcc -O3 -march=native -Wall -Wextra -o ruler1 ../first/ruler1.c
gcc -O3 -march=native -Wall -Wextra -o ruler2 ../second/ruler2.c
failures=0
while read -r n num den; do
  for strict in 1 0; do
    expected=NONE
    [ "$strict" = 1 ] || expected=FOUND
    first=$(./ruler1 decide "$n" "$num" "$den" "$strict" | grep -o 'verdict [A-Z]*' | tail -1)
    second=$(./ruler2 "$n" "$num" "$den" "$strict" | grep -o 'verdict [A-Z]*' | tail -1)
    verdict=PASS
    [ "$first" = "verdict $expected" ] && [ "$second" = "verdict $expected" ] || verdict=FAIL
    [ "$verdict" = PASS ] || failures=$((failures + 1))
    echo "N=$n R=$num/$den strict=$strict program1=${first#verdict } program2=${second#verdict } expected=$expected $verdict"
  done
done <<'TABLE'
14 45 14
35 86 11
44 133 17
45 8 1
50 421 47
56 285 28
TABLE
echo "published values failures $failures"
exit $((failures > 0))
