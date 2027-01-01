#!/bin/bash
cd "$(dirname "$0")/.."
for spec in "8 1000000 U" "12 1000000 U" "16 1000000 U" "20 1000000 U" "24 1000000 U" "28 1000000 U" "32 1000000 -" "36 10000000 -" "40 100000000 -"; do
  set -- $spec
  extra=""
  [ "$3" = U ] && extra="--unrestricted"
  python3 code/driver.py $1 $2 --threads 2 --sieve1 --sieve2 --lloop1 --lloop2 $extra --s1chunks 4 --s2chunks 4 --lchunks 8 > /dev/null
  echo "k=$1 done"
done
echo SMALL_K_DONE
