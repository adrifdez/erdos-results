#!/bin/bash
cd ~/ref301/work && mkdir -p lratctl && cd lratctl
cp ../cg/cgt_pool.txt pool30.txt
python3 ../../src/gen_cnf2.py 30 6 pool30.txt u.cnf tot min > /dev/null
cadical -q --lrat=true --binary=false u.cnf u.lrat > /dev/null; echo "cadical exit $? (20=UNSAT)"
echo "== genuine proof"; ../../lratcheck u.cnf u.lrat | tail -1
echo "== proof without its last line"; head -n -1 u.lrat > t1.lrat; ../../lratcheck u.cnf t1.lrat 2>&1 | tail -1
echo "== first lemma with a hint changed"
awk 'BEGIN{done=0} { if (!done && $2!="d") { n=0; for(i=2;i<=NF;i++){ if($i==0){n++; if(n==1){ $(i+1)=$(i+1)+1; done=1; break } } } } print }' u.lrat > t2.lrat; ../../lratcheck u.cnf t2.lrat 2>&1 | tail -1
echo "== every lemma with its hint list reversed"
awk '{ if ($2=="d") {print; next} z=0; for(i=2;i<=NF;i++) if($i==0){z=i;break}; out=$1; for(i=2;i<=z;i++) out=out" "$i; for(i=NF-1;i>z;i--) out=out" "$i; print out" 0" }' u.lrat > t3.lrat; ../../lratcheck u.cnf t3.lrat 2>&1 | tail -1
echo "== CNF with the cardinality root clause removed (formula becomes SAT)"
head -n -1 u.cnf | awk 'NR==1{$4=$4-1} {print}' > w.cnf; ../../lratcheck w.cnf u.lrat 2>&1 | tail -1
echo "== CNF with first edge clause removed"
awk 'NR==1{$4=$4-1; print; next} NR==2{next} {print}' u.cnf > w2.cnf; ../../lratcheck w2.cnf u.lrat 2>&1 | tail -1
echo "== K=7 must be SAT"; python3 ../../src/gen_cnf2.py 30 7 pool30.txt s.cnf tot min > /dev/null; cadical -q s.cnf > s.out; echo "cadical exit $? (10=SAT)"
