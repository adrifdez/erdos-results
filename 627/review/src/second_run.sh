#!/usr/bin/env bash
export LC_ALL=C
R="taskset -c 0-7 nice -n 10"
limit="$1"
rm -f s2.part.* s2.fin.*
work() {
  local r="$1" base stop=$((SECONDS + limit))
  awk -v r="$r" 'NR % 2 == r' s2.bases | while read -r base; do
    [ "$SECONDS" -lt "$stop" ] || break
    if timeout 120 $R ../second/bin/two_layer_search <<< "$base" 2> /dev/null > "s2.tmp.$r"; then
      nauty-labelg -q < "s2.tmp.$r" | sort -u | BASE="$base" awk '{print ENVIRON["BASE"], $0}' >> "s2.part.$r"
      echo "$base" >> "s2.fin.$r"
    fi
  done
}
work 0 & work 1 & wait
cat s2.part.* > s2.out
cat s2.fin.* > s2.finished
