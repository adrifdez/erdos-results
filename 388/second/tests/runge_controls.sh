#!/bin/bash
set -euo pipefail
cd "$(dirname "$0")/.."
mkdir -p tests/out/runge
for spec in "32 1000000000" "36 20000000000" "40 400000000000" "44 500000000000" "48 18000000000000" "52 1000000000000000"; do
  set -- $spec
  k=$1; x1=$2
  rm -f tests/out/runge/params_k$k.txt tests/out/runge/proof_k$k.txt
  echo "runge($k, $x1, \"tests/out/runge/params_k$k.txt\", \"tests/out/runge/proof_k$k.txt\")" | gp -q -f src/runge.gp 2>/dev/null
done
grep -H "ENCLOSURE_AND_DATA_OK\|^D \|^c = \|^c' = \|^L = \|one X per l" tests/out/runge/proof_k*.txt
