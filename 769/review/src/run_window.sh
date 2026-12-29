#!/bin/bash
set -u
root=$(cd "$(dirname "$0")/.." && pwd)
src=$root/src
work=$root/window
logs=$root/logs
mkdir -p "$work"
one() {
  local dim=$1 k=$2
  local modulus=$(( (1 << dim) - 1 ))
  local r=$(( k % modulus ))
  local out=$work/n${dim}_k${k}.txt
  python3 -I "$src/expand.py" "$root/data/n$dim/r$r.txt" "$k" "$out" || { echo "FAIL n=$dim k=$k expand"; return; }
  local a b size
  size=$(head -1 "$out" | awk '{print $3}')
  a=$("$src/cellcount" "$out" "$dim" "$r")
  b=$("$src/pairwise" "$out" "$dim" "$r")
  local status=FAIL
  if [ "$size" = "$k" ] && [ "${a%% *}" = PASS ] && [ "${b%% *}" = PASS ]; then status=PASS; fi
  echo "$status n=$dim k=$k r=$r header_size=$size cellcount=[${a#* }] pairwise=[${b%% *}]"
  rm -f "$out"
}
export -f one
export root src work
{
  for k in $(seq 1712 1742) 1890; do echo "5 $k"; done
  for k in $(seq 187779 187841); do echo "6 $k"; done
} | xargs -P 8 -L 1 bash -c 'one "$@"' _ | sed "s#$root/##g" | sort -t= -k2,2n -k3,3n > "$logs/window.log"
rmdir "$work" 2>/dev/null
echo "window: $(grep -c '^PASS' "$logs/window.log") PASS, $(grep -vc '^PASS' "$logs/window.log") other"
