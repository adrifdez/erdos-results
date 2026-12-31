#!/bin/bash
cd "$(dirname "$0")"
for n in $(seq 233 285); do
  file_b=$(ls logs/exact2a_$n.log logs/exact2b_$n.log logs/exact2c_$n.log logs/exact2d_$n.log 2>/dev/null | while read f; do grep -q "^STAGE1EXACT" $f && echo $f; done | head -1)
  if [ -z "$file_b" ]; then echo "N=$n B not finished"; continue; fi
  a=$(grep "^SURVIVOR" $file_b | awk "{print \$2}" | sort | md5sum | cut -c1-8)
  b=$(grep "^  survivor" logs/claim2_$n.log | sed "s/.*D=//" | sort | md5sum | cut -c1-8)
  ca=$(grep -c "^SURVIVOR" $file_b)
  cb=$(grep -c "^  survivor" logs/claim2_$n.log)
  same=$([ "$a" = "$b" ] && echo identical || echo DIFFERENT)
  echo "N=$n window 2x: B $ca survivors hash $a ($file_b), A $cb survivors hash $b: $same"
done
