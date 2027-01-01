#!/bin/sh
cd "$HOME/ref1189b"
d=sat/lrat/k26m4
cadical -q --lrat --no-binary $d/cube0.cnf $d/t.lrat > /dev/null
n=$(wc -l < $d/t.lrat)
echo "intact: $(./lrat_check $d/cube0.cnf $d/t.lrat)"
head -n $((n / 2)) $d/t.lrat > $d/t1.lrat
echo "truncated: $(./lrat_check $d/cube0.cnf $d/t1.lrat)"
awk 'BEGIN{done=0} { if (!done && $2 != "d") { for (i = 1; i <= NF; i++) if ($i == "0") { z = i; break } ; if (z + 1 < NF) { $(z + 1) = 1; done = 1 } } print }' $d/t.lrat > $d/t2.lrat
echo "hint changed: $(./lrat_check $d/cube0.cnf $d/t2.lrat)"
awk 'NR == 100 { a = $0; next } NR == 5000 { print; print a; next } { print }' $d/cube0.cnf > $d/swapped.cnf
echo "clauses reordered: $(./lrat_check $d/swapped.cnf $d/t.lrat)"
rm -f $d/t.lrat $d/t1.lrat $d/t2.lrat $d/swapped.cnf
