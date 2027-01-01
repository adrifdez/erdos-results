#!/bin/bash
set -u
here=$(cd "$(dirname "$0")" && pwd)
root=$(dirname "$here")
src=$root/src
data=${DATA:-$root/../data}
out=$here/out
build=$here/build
threads=${THREADS:-6}
brute_n=${BRUTE_N:-46}
kmax=${KMAX:-27}
mkdir -p "$out" "$build"
exec > >(tee -a "$out/run_controls.log") 2>&1
echo "start $(date -u +%FT%TZ) threads=$threads brute_n=$brute_n kmax=$kmax host_cpus=$(nproc)"
g++ -O3 -march=native -std=c++17 -pthread -Wall -Wextra -o "$build/sq2" "$src/sq2.cpp" || exit 1
gcc -O2 -Wall -o "$build/brute" "$src/brute.c" || exit 1
g++ -O2 -std=c++17 -pthread -DSQ2_SOURCE="\"$src/sq2.cpp\"" -o "$build/unit_test" "$here/unit_test.cpp" || exit 1
"$build/unit_test" | tee "$out/unit_test.txt"
t0=$(date +%s)
[ "${SKIP_BRUTE:-0}" = 1 ] || bash "$here/brute_control.sh" "$build/sq2" "$build/brute" "$brute_n" "$out/brute_vs_sq2.txt"
echo "brute control took $(( $(date +%s) - t0 ))s"
bash "$here/witness_control.sh" "$build/sq2" "$src/check.py" "$data/witnesses.txt" "$out/witnesses.txt"
t0=$(date +%s)
[ "${SKIP_KNOWN:-0}" = 1 ] || bash "$here/known_control.sh" "$build/sq2" "$src/summary.py" "$data/known_values.txt" 1 "$kmax" "$threads" "$build/known" "$out/known_values.txt"
echo "known-values control took $(( $(date +%s) - t0 ))s"
[ "${SKIP_BROKEN:-0}" = 1 ] || bash "$here/broken_builds.sh" "$src" "$data/known_values.txt" "$data/witnesses.txt" "$threads" "$build/broken" "$out/broken_builds.txt"
echo "end $(date -u +%FT%TZ)"
