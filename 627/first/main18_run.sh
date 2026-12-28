#!/usr/bin/env bash
set -euo pipefail
g++ -O3 -march=native -std=c++20 -pthread -Wall -Wextra -o extend extend.cpp
mkdir -p slices done
if [ ! -f bases.sha256 ]; then
  seq 0 27 | xargs -P 28 -I{} sh -c 'nauty-geng -kq 10 {}/28 | ../scratch627/filter 5 3 > part_{}.g6 2> /dev/null'
  cat part_*.g6 | LC_ALL=C sort | shuf --random-source=<(yes 627) > bases.g6
  rm part_*.g6
  split -l 250 -d -a 4 bases.g6 slices/b
  sha256sum bases.g6 > bases.sha256
fi
one_slice() {
  local name="$1"
  [ -f "done/$name.log" ] && return 0
  ./extend "slices/$name" 4 4 5 deepen all 1 1 > "done/$name.tmp" 2> "done/$name.err"
  grep -q '^bases' "done/$name.err"
  mv "done/$name.tmp" "done/$name.g6"
  mv "done/$name.err" "done/$name.log"
}
export -f one_slice
ls slices | xargs -P 28 -I{} bash -c 'set -euo pipefail; one_slice {}'
cat done/b*.log | awk '{b += $2; r += $4; a += $6; d += $12} END {print "bases", b, "raw", r, "accepted", a, "deep accepted", d}'
cat done/b*.g6 > m18.g6
./extend ../scratch627/r44_14_plus.g6 4 4 6 write maximal 1 28 > m18_ramsey.g6
for name in m18 m18_ramsey; do nauty-labelg -q "$name.g6" | LC_ALL=C sort -u > "${name}_unique.g6"; done
cat m18_unique.g6 m18_ramsey_unique.g6 | LC_ALL=C sort -u > m18_all.g6
wc -l m18_unique.g6 m18_ramsey_unique.g6 m18_all.g6
