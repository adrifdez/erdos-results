#!/usr/bin/env bash
export LC_ALL=C
root="$PWD"
fresh() {
  rm -rf "$root/t"; mkdir -p "$root/t/main18/slices" "$root/t/main18/done" "$root/t/scratch627"
  cp "$root/ram_small.g6" "$root/t/scratch627/r44_14_plus.g6"
  cp ../pipe/main18/extend.cpp "$root/t/main18/"
  sed 's/-P 28/-P 2/; s/maximal 1 28/maximal 1 2/' ../pipe/main18/run.sh > "$root/t/main18/run.sh"
  cp "$root/bases10.g6" "$root/t/main18/bases.g6"
  (cd "$root/t/main18"; split -l 2 -d -a 4 bases.g6 slices/b; sha256sum bases.g6 > bases.sha256)
}
go() { (cd "$root/t/main18"; taskset -c 0-7 nice -n 10 bash run.sh > out.log 2>&1; echo "$1: exit $? | $(head -1 out.log) | $(grep 'm18_all\|tables\|too many' out.log | tr '\n' ' ') | $(wc -l < m18_all.g6 2> /dev/null || echo none)"); }
fresh; go baseline; cp t/main18/m18_all.g6 base_all
rm t/main18/done/b0001.g6; go "missing output, log present"
cp -r t/main18 keep; rm -rf keep
fresh; go again > /dev/null; f=t/main18/done/b0002.g6; head -c $(($(stat -c %s "$f") / 2)) "$f" > x; cp x "$f"; go "truncated output, log present"
fresh; rm t/main18/slices/b0003; go "missing slice"
fresh; head -c 17 t/main18/slices/b0001 > x; cp x t/main18/slices/b0001; go "slice cut inside its second graph"
fresh; head -1 t/main18/slices/b0001 > x; cp x t/main18/slices/b0001; go "slice with one graph lost"
fresh; printf 'I?`Ihd\nI?EaAtmLo\n' > t/main18/slices/b0000; go "short graph6 line"
fresh; printf 'G?`Ihd\n' >> t/main18/slices/b0000; go "extra graph of another order"
fresh; sed -i 's/kDeepWords = 6/kDeepWords = 1/' t/main18/extend.cpp; go "table limit 64"
fresh; (cd t/main18; g++ -O3 -march=native -std=c++20 -pthread -o e extend.cpp; ./e slices/b0000 4 4 5 deepen all 1 1 > /dev/full 2> e.err; echo "full disk: exit $? | $(cat e.err)")
fresh; cp bases10.g6 y; { cat bases10.g6; head -1 bases10.g6; python3 -I ../pipe/chain/relabel.py < bases10.g6; } > t/main18/bases.g6; (cd t/main18; rm slices/*; split -l 2 -d -a 4 bases.g6 slices/b); go "duplicated and relabelled graphs"; cmp t/main18/m18_all.g6 base_all && echo "same final list"
