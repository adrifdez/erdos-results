#!/usr/bin/env bash
export LC_ALL=C
c="$(cd ../pipe/chain && pwd)/compare.sh"
a=big2000.g6
shuf -n 2000 --random-source=<(yes c) ../../main18/m18_all.g6 > $a
try() { out="$(bash "$c" t "$2" "$3" 2>&1)"; code=$?; echo "$1 -> exit $code | $(tail -1 <<< "$out")"; }
python3 -I ../pipe/chain/relabel.py < $a > rel.g6; try "relabelled copy" $a rel.g6
tail -n +2 rel.g6 > less.g6; try "one graph fewer" $a less.g6
{ cat less.g6; tail -1 less.g6; } > dup.g6; try "one graph replaced by a duplicate" $a dup.g6
{ cat rel.g6; tail -5 rel.g6; } > more.g6; try "same set with duplicates" $a more.g6
{ tail -n +2 $a; head -1 $a | ../peel 18 1 | head -1; } > edge.g6; try "one graph with an edge removed" $a edge.g6
: > empty1; : > empty2; try "two empty files" empty1 empty2; try "empty against full" empty1 $a
try "missing file" $a nothere.g6
head -c -10 $a > cut.g6; try "last line cut" cut.g6 cut.g6
head -c -1 $a > nonl.g6; try "no final newline" $a nonl.g6
sed '7s/^Q/P/' $a > bad.g6; try "malformed line" $a bad.g6
nauty-copyg -s $a sp.s6 2> /dev/null; try "same graphs in sparse6" $a sp.s6
{ echo -n '>>graph6<<'; cat $a; } > head.g6; try "with header" $a head.g6
nauty-genrang -r3 -g 10 1 > /dev/null 2>&1
nauty-geng -cq 8 9:9 > e9; nauty-geng -cq 8 10:10 > e10; try "different edge counts" e9 e10
nauty-geng -cq -d3D3 12 > cub; split -n l/2 cub cubp.; try "disjoint halves of the cubic graphs" cubp.aa cubp.ab
try "directory as file" $a .
bash "$c" one $a rel.g6 two $a less.g6 three $a rel.g6 > z; echo "exit with a middle difference $?"; cat z
