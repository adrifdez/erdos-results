#!/bin/bash
set -u
cd "$(dirname "$0")"
THREADS=${THREADS:-8}
mkdir -p bin out/main out/skip out/brute out/mutant_square out/mutant_target out/mutant_lowfilter
compile() {
  [ -x "bin/$1" ] || g++ -O3 -march=native -std=c++17 -pthread -o "bin/$1" "$2" -lgmp || exit 1
}
compile powerful1108 src/powerful1108.cpp
sed 's/if (sum != 0 \&\& sum != p2) {/if (true) {/' src/powerful1108.cpp > bin/mutant_square.cpp
sed 's/u32 target = hp == 0 ? 0 : static_cast<u32>(p - hp);/u32 target = static_cast<u32>((p - hp + 1) % p);/' src/powerful1108.cpp > bin/mutant_target.cpp
sed -e 's/legendre(a + 1, p) >= 2/legendre(a + 1, p) >= 1/' -e 's/legendre(a + 1, p) < 2/legendre(a + 1, p) < 1/' src/powerful1108.cpp > bin/mutant_lowfilter.cpp
for m in mutant_square mutant_target mutant_lowfilter; do
  cmp -s src/powerful1108.cpp "bin/$m.cpp" && { echo "mutant $m unchanged"; exit 1; }
  compile "$m" "bin/$m.cpp"
done
run() {
  local file=$1; shift
  grep -q '^RESULT' "$file" 2>/dev/null && return 0
  nice -n 19 "$@" > "$file.tmp" && mv "$file.tmp" "$file"
}
for n in $(seq 1 32); do run "out/main/n$n.txt" bin/powerful1108 "$n" "$THREADS"; done
for n in $(seq 1 30); do run "out/skip/n$n.txt" bin/powerful1108 "$n" "$THREADS" 1; done
for m in mutant_square mutant_target mutant_lowfilter; do
  for n in $(seq 1 20); do run "out/$m/n$n.txt" "bin/$m" "$n" "$THREADS"; done
done
[ -f out/brute/brute_1_16.txt ] || { nice -n 19 python3 -I src/brute1108.py 16 > out/brute/brute_1_16.tmp && mv out/brute/brute_1_16.tmp out/brute/brute_1_16.txt; }
echo CONTROLS_DONE
for n in 33 34 35 36; do run "out/main/n$n.txt" bin/powerful1108 "$n" "$THREADS"; done
echo RUN_DONE
