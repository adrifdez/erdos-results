#!/bin/bash
cd "$(dirname "$0")"
while [ ! -f logs/mutants_summary.txt ] || ! grep -q DONE logs/mutants_summary.txt; do sleep 10; done
claim_a_num=25653222787198974342011822519
claim_a_den=47770176319902242648315015924938743233420401955089788596407949112000
claim_b_num=3653591900038880871091660127941
claim_b_den=28996983046634809672424350929465949070258111458083964080687253165153200
run() {
  label=$1; shift
  echo "$label: $(./delta311 "$@" 2>&1 | grep -E '^RESULT|^FATAL|^WARNING' | tr '\n' ' ' | sed 's/delta=[0-9]*\/[0-9]* //')" >> logs/controls_summary.txt
}
run "claim doubled N=227" 227 $(python3 -c "from fractions import Fraction as F; x=F($claim_b_num,$claim_b_den)*2; print(f'{x.numerator}/{x.denominator}')") 2 44 5
run "claim halved N=227" 227 $(python3 -c "from fractions import Fraction as F; x=F($claim_b_num,$claim_b_den)/2; print(f'{x.numerator}/{x.denominator}')") 2 44 5
run "claim of N=226 used at N=227" 227 $claim_a_num/$claim_a_den 2 44 5
run "claim doubled N=221" 221 $(python3 -c "from fractions import Fraction as F; x=F($claim_a_num,$claim_a_den)*2; print(f'{x.numerator}/{x.denominator}')") 2 44 5
run "claim numerator+1 N=221" 221 $(python3 -c "print(str($claim_a_num+1)+'/'+str($claim_a_den))") 2 44 5
run "budget 36 N=227" 227 $claim_b_num/$claim_b_den 2 36 5
run "budget 50 N=227" 227 $claim_b_num/$claim_b_den 2 50 5
run "bitmap prime 7 N=227" 227 $claim_b_num/$claim_b_den 2 44 5 1e8
run "budget 36 N=221" 221 $claim_a_num/$claim_a_den 2 36 5
run "bitmap prime 7 N=221" 221 $claim_a_num/$claim_a_den 2 44 5 1e8
echo "python claim doubled N=227: $(python3 stage1_exact.py 227 $(python3 -c "from fractions import Fraction as F; x=F($claim_b_num,$claim_b_den)*2; print(f'{x.numerator}/{x.denominator}')") 2 40 | grep STAGE1EXACT)" >> logs/controls_summary.txt
echo "python claim doubled N=221: $(python3 stage1_exact.py 221 $(python3 -c "from fractions import Fraction as F; x=F($claim_a_num,$claim_a_den)*2; print(f'{x.numerator}/{x.denominator}')") 2 40 | grep STAGE1EXACT)" >> logs/controls_summary.txt
echo DONE >> logs/controls_summary.txt
