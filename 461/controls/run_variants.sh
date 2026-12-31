#!/usr/bin/env bash
set -euo pipefail
cd "$(dirname "$0")"
mkdir -p out
gcc -O3 -march=native -o part461 part461.c
gcc -O3 -march=native -o brute461 brute461.c
make_variant() {
  local name=$1 from=$2 to=$3
  python3 -I -c "
import sys
s=open('dfs461.c').read()
assert s.count(sys.argv[1])==1, sys.argv[1]
open('dfs461_'+sys.argv[3]+'.c','w').write(s.replace(sys.argv[1],sys.argv[2]))
" "$from" "$to" "$name"
  gcc -O3 -march=native -o dfs461_$name dfs461_$name.c
}
make_variant lookahead 'can_fit = classes() <= ub;' 'can_fit = classes() < ub;'
make_variant reflection 'return (((-r - t - 1) % m) + m) % m;' 'return (((-r - t) % m) + m) % m;'
make_variant third 'set_value(pos, nv >= t ? 0 : (int)nv);' 'set_value(pos, 3 * nv >= t ? 0 : (int)nv);'
make_variant cap 'pt.mult[pt.count] = v == a ? 0 : (uint16_t)mult;' 'pt.mult[pt.count] = (uint16_t)mult;'
sha256sum *.c > out/sources.sha256
for name in lookahead reflection third cap; do
  [ -s out/$name.txt ] || ./small_controls.sh ./dfs461_$name ./part461 ./brute461 4 13 > out/$name.part && mv out/$name.part out/$name.txt
done
for name in lookahead reflection third cap; do
  for entry in 60:29 65:32 69:33; do
    t=${entry%%:*}; m=${entry##*:}
    echo "$name t=$t m=$m below: $(./dfs461_$name $t $((m-1)) 0 1000000000 | tail -1) | at: $(./dfs461_$name $t $m 0 1000000000 | tail -1)" >> out/table_variants.txt
  done
done
echo controls2 done
