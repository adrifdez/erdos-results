#!/usr/bin/env bash
set -euo pipefail
dfs=$1
part=$2
brute=$3
first_t=$4
last_t=$5
period() {
  python3 -c "
t=$1
q=1
for p in range(2,t):
    if all(p%d for d in range(2,int(p**0.5)+1)):
        m=p
        while m<t: m*=p
        q*=m
print(q)"
}
minimum() {
  local program=$1 t=$2 flags=$3
  for u in $(seq 1 $t); do
    if $program $t $u 0 1000000000 $flags | tail -1 | grep -q 'verdict FOUND'; then echo $u; return; fi
  done
}
for t in $(seq $first_t $last_t); do
  q=$(period $t)
  b=$($brute $t 0 $q | sed 's/.*min=\([0-9]*\).*/\1/')
  d1=$(minimum $dfs $t "1 1 1 1")
  d0=$(minimum $dfs $t "0 0 0 1")
  s1=$(minimum $part $t "1 1 1")
  s0=$(minimum $part $t "0 0 0")
  status=ok
  for v in $d1 $d0 $s1 $s0; do [[ "$v" == "$b" ]] || status=MISMATCH; done
  echo "t=$t period=$q brute=$b first=$d1 first_plain=$d0 second=$s1 second_plain=$s0 $status"
done
