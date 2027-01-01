#!/bin/bash
set -uo pipefail
cd "$(dirname "$0")/.."
T=tests/out/tamper
mkdir -p $T
D=tests/out/full/run_k44
P=$D/params.txt
rm -f $T/RESULTS.txt
for what in c_num cp_num DQ10; do
  python3 - $P $T/params_$what.txt $what <<'PY'
import sys
src, dst, what = sys.argv[1:4]
out = []
for line in open(src).read().splitlines():
    p = line.split()
    if what == "DQ10" and p[:2] == ["DQ", "10"]:
        line = f"DQ 10 {int(p[2]) + 2}"
    elif p[0] == what:
        v = int(p[1])
        line = f"{p[0]} {v - 1 if v < 0 else v + 1}"
    out.append(line)
open(dst, "w").write("\n".join(out) + "\n")
PY
  python3 src/summary.py --params $T/params_$what.txt --proof-log $D/proof_log.txt --xdir $D/x --ldir $D/l \
    --out $T/summary_$what.txt > /dev/null
  if grep -q "^INCOMPLETE" $T/summary_$what.txt && grep -q "independent recheck of Q, D, c, c' failed" $T/summary_$what.txt; then
    echo "PASS tampered $what rejected: $(grep '^  ' $T/summary_$what.txt | grep -v 'failed re-verification' | tr -s ' ' | tr '\n' ';') $(grep -c 'failed re-verification' $T/summary_$what.txt) window hits fail re-verification" | tee -a $T/RESULTS.txt
  else
    echo "FAIL tampered $what accepted" | tee -a $T/RESULTS.txt
  fi
done
python3 src/summary.py --params $P --proof-log $D/proof_log.txt --xdir $D/x --ldir $D/l --out $T/summary_untouched.txt > /dev/null
echo "untouched k=44 data: $(grep 'Python recheck' $T/summary_untouched.txt); $(tail -n 1 $T/summary_untouched.txt)" | tee -a $T/RESULTS.txt
