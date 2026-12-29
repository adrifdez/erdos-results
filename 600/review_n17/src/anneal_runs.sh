#!/bin/bash
cd "$(dirname "$0")/.." || exit 1
mkdir -p work/anneal
out=logs/anneal.log
run() {
  local n=$1 m=$2 k=$3 seconds=$4 seed=$5
  local graph="work/anneal/n${n}_m${m}_k${k}_s${seed}.graph"
  local result
  result=$(bin/anneal "$n" "$m" "$k" "$seconds" "$seed" "$graph" < /dev/null)
  echo "$(date -Is) seed=$seed $result" >> "$out"
  if [ -f "$graph" ]; then
    echo "  checkgraph: $(bin/checkgraph "$graph" "$k" "$m" < /dev/null | tr '\n' ' ')" >> "$out"
    cp "$graph" logs/
  fi
}
while read -r n m k seconds seed; do
  [ -z "$n" ] && continue
  run "$n" "$m" "$k" "$seconds" "$seed"
done < "${1:-src/anneal_specs.txt}"
echo "$(date -Is) anneal batch done" >> "$out"
