#!/bin/bash
set -uo pipefail
cd "$(dirname "$0")"
THREADS="${THREADS:-8}"
mkdir -p bin out
g++ -O3 -march=native -std=c++17 -pthread -o bin/chain695 src/chain695.cpp || exit 1
sed 's/for (u64 t = 1; t <= t_max; t++, p += step) {/for (u64 t = 1; t < t_max; t++, p += step) {/' src/chain695.cpp > bin/mutant_tmax.cpp
sed 's/for (u64 m = q; m < next_bits; m += q) marks.set_atomic(m);/for (u64 m = 2 * q; m < next_bits; m += q) marks.set_atomic(m);/' src/chain695.cpp > bin/mutant_mark.cpp
sed 's/increment\[k\] = step % kWheelPrimes\[k\];/increment[k] = (step + 2) % kWheelPrimes[k];/' src/chain695.cpp > bin/mutant_wheel.cpp
sed 's/if (x == mont.one) return false;/if (x == mont.one) return true;/' src/chain695.cpp > bin/mutant_mr.cpp
for m in mutant_tmax mutant_mark mutant_wheel mutant_mr; do
  cmp -s src/chain695.cpp "bin/$m.cpp" && { echo "$m unchanged"; exit 1; }
  g++ -O3 -march=native -std=c++17 -pthread -o "bin/$m" "bin/$m.cpp" || exit 1
done
if [ ! -s out/brute.txt ]; then
  python3 -I src/brute695.py 4000000 6:100000 8:200000 10:1000000 12:4000000 9:3999999 11:2718281 7:65537 13:4000000 5:4000000 4:4000000 > out/brute.txt.tmp && mv out/brute.txt.tmp out/brute.txt
fi
if ! grep -q '^PASS' out/controls_main.txt 2>/dev/null; then
  bash src/run_controls.sh bin/chain695 out/brute.txt out/controls_main > out/controls_main.txt
fi
for m in mutant_tmax mutant_mark mutant_wheel mutant_mr; do
  [ -s "out/controls_$m.txt" ] || bash src/run_controls.sh "bin/$m" out/brute.txt "out/controls_$m" > "out/controls_$m.txt"
done
run_case() {
  local name=$1
  shift
  if ! grep -q '^result' "out/$name.txt" 2>/dev/null; then
    /usr/bin/time -v bin/chain695 "$@" > "out/$name.txt.tmp" 2> "out/$name.time" && mv "out/$name.txt.tmp" "out/$name.txt"
  fi
}
run_case k21 21 65000000000000 7 "$THREADS"
run_case k21_below 21 64750853277598 7 "$THREADS"
run_case k22 22 866284735109723 7 "$THREADS"
python3 -I src/check_published.py src/published_values.txt src/published_k21.txt out/k21.txt > out/check_k21.txt
python3 -I src/check_published.py src/published_values.txt - out/k21_below.txt out/k22.txt > out/check_k21_below_k22.txt
run_case m23_k8 23 2957807053316399 8 "$THREADS"
run_case m23_k7 23 2957807053316399 7 "$THREADS"
python3 -I src/check_published.py src/published_values.txt - out/m23_k8.txt out/m23_k7.txt > out/check_m23.txt
diff <(grep '^level' out/m23_k8.txt | sed 's/ stage=.*//' | awk '$2 != "j=1" && $2 != "j=2"') <(grep '^level' out/m23_k7.txt | sed 's/ stage=.*//' | awk '$2 != "j=1" && $2 != "j=2"') > out/diff_k8_k7.txt && echo same > out/diff_k8_k7.status || echo different > out/diff_k8_k7.status
{
  echo "controls_main: $(tail -1 out/controls_main.txt)"
  for m in mutant_tmax mutant_mark mutant_wheel mutant_mr; do echo "controls_$m: $(tail -1 "out/controls_$m.txt")"; done
  echo "check_k21: $(tail -1 out/check_k21.txt)"
  echo "check_k21_below_k22: $(tail -1 out/check_k21_below_k22.txt)"
  grep '^result' out/k21.txt out/k21_below.txt out/k22.txt out/m23_k8.txt out/m23_k7.txt
  echo "check_m23: $(tail -1 out/check_m23.txt)"
  echo "levels k8 vs k7: $(cat out/diff_k8_k7.status)"
  grep -h '^chain\|^height_by' out/m23_k8.txt
} > out/summary.txt
cat out/summary.txt
