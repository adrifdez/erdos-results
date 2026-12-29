#!/bin/bash
cd "${REF600_DIR:-.}"
mkdir -p logs/validate work
run() {
  n=$1; k=$2; M=$3
  sat=$(taskset -c 0-7 nice -n 10 python3 sat600.py --n $n --k $k --m $M --stop-on-sat --out logs/validate/n${n}_k${k}_m${M}.jsonl --workdir work | tail -1)
  unsat=$(taskset -c 0-7 nice -n 10 python3 sat600.py --n $n --k $k --m $((M+1)) --out logs/validate/n${n}_k${k}_m$((M+1)).jsonl --workdir work | tail -1)
  echo "n=$n k=$k bruteforce_M=$M | at M: $sat | at M+1: $unsat"
}
while read n k M; do run $n $k $M; done <<LIST
3 1 3
3 2 3
3 3 3
4 1 3
4 2 6
4 3 6
5 1 6
5 2 8
5 3 10
6 1 6
6 2 12
6 3 12
6 4 15
7 1 9
7 2 15
7 3 16
7 4 18
8 1 12
8 2 18
8 3 21
8 4 24
9 1 18
9 2 21
9 3 27
9 4 28
10 1 18
10 2 26
10 3 31
10 4 33
LIST
