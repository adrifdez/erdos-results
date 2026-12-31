#!/usr/bin/env bash
set -euo pipefail
cd "$(dirname "$0")"
mkdir -p out
gcc -O3 -march=native -Wall -Wextra -o dfs461 dfs461.c
gcc -O3 -march=native -Wall -Wextra -o part461 part461.c
gcc -O3 -march=native -Wall -Wextra -o brute461 brute461.c
sed 's/set_value(pos, nv >= t ? 0 : (int)nv);/set_value(pos, nv >= t - 1 ? 0 : (int)nv);/' dfs461.c > dfs461_broken.c
sed 's/ok = refine(cls, vecs\[q\]\[j\].val, NULL) <= bound;/ok = refine(cls, vecs[q][j].val, NULL) < bound;/' part461.c > part461_broken.c
! cmp -s dfs461.c dfs461_broken.c
! cmp -s part461.c part461_broken.c
gcc -O3 -march=native -o dfs461_broken dfs461_broken.c
gcc -O3 -march=native -o part461_broken part461_broken.c
sha256sum *.c *.sh *.py > out/sources.sha256
[ -s out/small.txt ] || ./small_controls.sh ./dfs461 ./part461 ./brute461 4 13 > out/small.part && mv out/small.part out/small.txt
[ -s out/broken.txt ] || ./small_controls.sh ./dfs461_broken ./part461_broken ./brute461 4 13 > out/broken.part && mv out/broken.part out/broken.txt
table="44:22 45:23 46:23 47:23 48:24 49:24 50:25 51:25 52:26 53:27 54:27 55:27 56:28 57:28 58:28 59:29 60:29 61:30 62:30 63:31 64:31 65:32 66:32 67:32 68:33 69:33"
if [ ! -s out/table.txt ]; then
  : > out/table.part
  for entry in $table; do
    t=${entry%%:*}; m=${entry##*:}
    for program in dfs461 part461; do
      if [ $program = dfs461 ]; then flags="1 1 1 1"; else flags="1 1 1"; fi
      below=$(./$program $t $((m-1)) 0 1000000000 $flags | tail -1)
      at=$(./$program $t $m 0 1000000000 $flags | grep -E '^(FOUND|DONE)' | tr '\n' ' ')
      echo "t=$t m=$m $program below: $below | at: $at" >> out/table.part
    done
  done
  mv out/table.part out/table.txt
fi
grep -h FOUND out/table.txt | sed 's/.*at: //' > out/table_witnesses.txt
python3 -I check_witness.py out/table_witnesses.txt > out/table_witness_check.txt
echo controls done
