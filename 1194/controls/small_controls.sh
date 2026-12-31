#!/bin/bash
set -euo pipefail
cd "$(dirname "$0")"
gcc -O3 -march=native -Wall -Wextra -o brute1194 brute1194.c
gcc -O3 -march=native -Wall -Wextra -o ruler1 ../first/ruler1.c
gcc -O3 -march=native -Wall -Wextra -o ruler2 ../second/ruler2.c
length_for() {
  case $1 in
    16|17) echo 74 ;;
    18) echo 83 ;;
    19) echo 90 ;;
    *) echo $((4 * $1)) ;;
  esac
}
for n in $(seq 1 19); do
  brute=$(./brute1194 "$n" "$(length_for "$n")")
  value=$(echo "$brute" | sed -E 's/.*min=([0-9]+\/[0-9]+).*/\1/')
  certified=$(echo "$brute" | sed -E 's/.*certified=([01]).*/\1/')
  num=${value%/*}
  den=${value#*/}
  first=$(./ruler1 optimize "$n" 7 1 0 | grep '^IMPROVED' | tail -1)
  first_value=$(python3 -I -c "from fractions import Fraction as F; import re,sys; m=re.search(r'score=(\d+)/(\d+)', sys.argv[1]); x=F(int(m[1]), int(m[2])); print(f'{x.numerator}/{x.denominator}')" "$first")
  strict=$(./ruler2 "$n" "$num" "$den" 1 | grep -o 'verdict [A-Z]*')
  loose=$(./ruler2 "$n" "$num" "$den" 0 | grep -o 'verdict [A-Z]*')
  verdict=PASS
  [ "$certified" = 1 ] || verdict=FAIL
  [ "$first_value" = "$value" ] || verdict=FAIL
  [ "$strict" = "verdict NONE" ] || verdict=FAIL
  [ "$loose" = "verdict FOUND" ] || verdict=FAIL
  echo "N=$n brute=$value certified=$certified program1=$first_value program2_strict=${strict#verdict } program2_le=${loose#verdict } $verdict"
done
