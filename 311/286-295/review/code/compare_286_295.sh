#!/bin/bash
cd "$(dirname "$0")/../logs"
for n in $(seq 286 295); do
  hash() { sort | md5sum | cut -c1-8; }
  a=$(grep "^  survivor" A_$n.log | sed "s/.*D=//" | hash); ca=$(grep -c "^  survivor" A_$n.log)
  b=$(grep "^SURVIVOR" B_$n.log 2>/dev/null | awk '{print $2}' | hash); cb=$(grep -c "^SURVIVOR" B_$n.log 2>/dev/null)
  r=$(grep "^SURVIVOR" C_ratio_$n.log | awk '{print $2}' | hash); cr=$(grep -c "^SURVIVOR" C_ratio_$n.log)
  p=$(grep "^SURVIVOR" C_prime_$n.log | awk '{print $2}' | hash); cp=$(grep -c "^SURVIVOR" C_prime_$n.log)
  verdict=$([ "$a" = "$b" ] && [ "$a" = "$r" ] && [ "$a" = "$p" ] && echo identical || echo DIFFERENT)
  echo "N=$n window 2x survivors: A $ca ($a), B $cb ($b), C-ratio $cr ($r), C-prime $cp ($p): $verdict"
done
