#!/usr/bin/env bash
set -uo pipefail
binary=${1:?binary}
out=${2:-tests/out/published}
mkdir -p "$out"
failures=0

run_case() {
  local name=$1 chain_length=$2 bound=$3 limit=$4
  rm -rf "$out/work_$name"
  /usr/bin/time -v -o "$out/resources_$name.txt" "$binary" "$chain_length" "$bound" --threads 8 \
    --phase-a-limit "$limit" --work "$out/work_$name" --summary "$out/summary_$name.txt" \
    --top-lists "$out/top_levels_$name.txt" > /dev/null 2> "$out/log_$name.txt" || {
    echo "FAIL $name exited with an error"
    failures=$((failures + 1))
  }
  cp "$out/work_$name/timing.txt" "$out/timing_$name.txt"
  rm -rf "$out/work_$name"
}

run_case H17_M17 17 22111003847 3000000000
run_case H17_M17_minus_1 17 22111003846 3000000000
run_case H21_backlands 21 65000000000000 16000000000
run_case H22_M22 22 866284735109723 110000000000
run_case H22_M22_minus_1 22 866284735109722 110000000000

python3 tools/check_published.py \
  --minima "$out/summary_H17_M17.txt" 17 \
  --expect "$out/summary_H17_M17.txt" 17 1 22111003847 \
  --expect "$out/summary_H17_M17_minus_1.txt" 17 0 - \
  --h21 "$out/summary_H21_backlands.txt" \
  --h22 "$out/summary_H22_M22.txt" \
  --h22-below "$out/summary_H22_M22_minus_1.txt" || failures=$((failures + 1))

for name in H17_M17 H17_M17_minus_1 H21_backlands H22_M22 H22_M22_minus_1; do
  grep -q "^height_checks all ok" "$out/summary_$name.txt" && echo "PASS oracle height checks $name" || {
    echo "FAIL oracle height checks $name"
    failures=$((failures + 1))
  }
done

python3 tools/chain_check.py --label "published M_21 witness chain" --expect-length 21 \
  --certificate-out "$out/pratt_published_M21.txt" \
  2 5 11 89 179 359 719 1439 25903 103613 207227 7874627 346483589 692967179 1385934359 2771868719 \
  55437374381 110874748763 16187713319399 32375426638799 64750853277599 || failures=$((failures + 1))
python3 tools/chain_check.py --label "published M_22 witness chain" --expect-length 22 \
  --certificate-out "$out/pratt_published_M22.txt" \
  2 5 11 89 179 359 719 1439 25903 103613 621679 2486717 14920303 179043637 716174549 1432349099 \
  25782283783 1082855918887 10828559188871 21657118377743 433142367554861 866284735109723 || failures=$((failures + 1))
for name in H17_M17 H21_backlands H22_M22; do
  python3 tools/chain_check.py --from-summary "$out/summary_$name.txt" --label "program chain $name" ||
    failures=$((failures + 1))
done
published_21="chain 21: 2 5 11 89 179 359 719 1439 25903 103613 207227 7874627 346483589 692967179 1385934359 2771868719 55437374381 110874748763 16187713319399 32375426638799 64750853277599"
published_22="chain 22: 2 5 11 89 179 359 719 1439 25903 103613 621679 2486717 14920303 179043637 716174549 1432349099 25782283783 1082855918887 10828559188871 21657118377743 433142367554861 866284735109723"
[ "$(grep '^chain' "$out/summary_H21_backlands.txt")" = "$published_21" ] && echo "PASS program chain for M_21 equals the published witness" || {
  echo "FAIL program chain for M_21 differs from the published witness"
  failures=$((failures + 1))
}
[ "$(grep '^chain' "$out/summary_H22_M22.txt")" = "$published_22" ] && echo "PASS program chain for M_22 equals the published witness" || {
  echo "FAIL program chain for M_22 differs from the published witness"
  failures=$((failures + 1))
}
echo "published controls failures: $failures"
exit $((failures > 0))
