#!/usr/bin/env bash
set -euo pipefail
main="${MAIN:?folder of the first program run}"
scratch="${SCRATCH:?folder of the last step}"
log="${LOG:?log of the last step}"
failures=0
check() { if eval "$2"; then echo "OK $1"; else echo "FAILED $1"; failures=$((failures + 1)); fi; }
lines() { wc -l < "$1"; }
valid18() { LC_ALL=C awk 'length($0) != 27 || $0 !~ /^Q[?-~]+$/ { bad++ } END { exit bad > 0 }' "$1"; }

check "694057 bases" '[ "$(lines "$main/bases.g6")" = 694057 ]'
check "bases match their hash" '(cd "$main" && sha256sum -c --quiet bases.sha256)'
check "slices join to the bases" '[ "$(cat "$main"/slices/b* | sha256sum)" = "$(sha256sum < "$main/bases.g6")" ]'
slices=$(ls "$main/slices" | wc -l)
check "every slice has a log and an output" '[ "$(ls "$main"/done/*.log | wc -l)" = "$slices" ] && [ "$(ls "$main"/done/*.g6 | wc -l)" = "$slices" ]'
mismatch=0
for slice in "$main"/slices/b*; do
  name="${slice##*/}"
  read -r _ read_bases _ _ _ _ _ _ _ _ _ deep < "$main/done/$name.log"
  [ "$read_bases" = "$(lines "$slice")" ] && [ "$deep" = "$(lines "$main/done/$name.g6")" ] || { echo "slice $name: log says $read_bases and $deep"; mismatch=$((mismatch + 1)); }
done
check "every slice read all its bases and wrote what its log counts" '[ "$mismatch" = 0 ]'
check "all slice outputs are graph6 lines for 18 vertices" 'cat "$main"/done/b*.g6 | valid18 /dev/stdin'
check "joined output equals the slice outputs" '[ "$(sha256sum < "$main/m18.g6")" = "$(cat "$main"/done/b*.g6 | sha256sum)" ]'
check "Ramsey part read 130046 graphs and wrote 106" 'grep -q "^bases 130046 .* accepted 106 " "$main/output.log" && [ "$(lines "$main/m18_ramsey.g6")" = 106 ] && [ "$(lines "$scratch/r44_14_plus.g6")" = 130046 ]'
check "19029 distinct M" '[ "$(lines "$main/m18_all.g6")" = 19029 ] && [ "$(LC_ALL=C sort -u "$main/m18_all.g6" | wc -l)" = 19029 ]'
check "M list used by the last step is the same file" 'cmp -s "$main/m18_all.g6" "$scratch/m18_all.g6"'
check "closure has 2741335 graphs, all for 18 vertices" '[ "$(lines "$scratch/g18.g6")" = 2741335 ] && valid18 "$scratch/g18.g6"'
check "closure contains every M" '[ "$(LC_ALL=C sort -u "$scratch/g18.g6" "$main/m18_all.g6" | wc -l)" = 2741335 ]'
check "last step read the whole closure and found nothing" 'grep -q "^bases 2741335 nodes [0-9]* most choices [0-9]* found 0$" "$log"'
check "no 22-vertex graph written" '[ ! -s "$scratch/g22a4.g6" ]'
echo "failures $failures"
exit "$((failures > 0))"
