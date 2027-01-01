#!/bin/bash
set -u
cd "$(dirname "$0")"
THREADS="${THREADS:-8}"
DEPTH="${DEPTH:-10}"
TARGETS="${TARGETS:-259:28 281:29 294:30 318:31}"
mkdir -p out

log() { echo "$(date -u +%Y-%m-%dT%H:%M:%SZ) $*" | tee -a out/progress.log; }

write_summary() {
  {
    echo "# Erdos 33, program 1: finite square completion, targets q(N) > k"
    echo "# threads=$THREADS split_depth=$DEPTH updated=$(date -u +%Y-%m-%dT%H:%M:%SZ)"
    echo "# controls: $(tail -1 out/controls.txt 2>/dev/null)"
    for t in $TARGETS; do
      k=${t##*:}
      n=${t%%:*}
      if [ -s "out/k${k}_n${n}_summary.txt" ]; then
        cat "out/k${k}_n${n}_summary.txt"
      else
        echo "RESULT k=$k N=$n NOT_STARTED"
      fi
    done
  } > out/summary.txt.tmp && mv out/summary.txt.tmp out/summary.txt
}

log "start threads=$THREADS depth=$DEPTH targets=$TARGETS"
if ! g++ -O3 -march=native -std=c++17 -o sqcover sqcover.cpp -lpthread || ! gcc -O2 -o brute brute.c; then
  log "build failed"
  exit 1
fi

THREADS="$THREADS" CONTROL_WORK=out/control_work bash controls.sh target > out/controls.txt 2>&1
controls_status=$?
log "$(tail -1 out/controls.txt)"
if [ "$controls_status" -ne 0 ]; then
  write_summary
  exit 1
fi
rm -rf out/control_work

for t in $TARGETS; do
  n=${t%%:*}
  k=${t##*:}
  tag="k${k}_n${n}"
  manifest="out/${tag}_manifest.txt"
  pieces="out/${tag}_pieces"
  if [ -s "out/${tag}_summary.txt" ] && grep -qE ' (INFEASIBLE|COVERS) ' "out/${tag}_summary.txt"; then
    log "k=$k N=$n already decided: $(tail -1 "out/${tag}_summary.txt")"
    continue
  fi
  if [ -f "$manifest" ]; then
    ./sqcover split "$n" "$k" "$DEPTH" "$manifest.check" > /dev/null || { log "split failed k=$k"; exit 1; }
    if ! cmp -s "$manifest" "$manifest.check"; then
      log "existing manifest for k=$k differs from a fresh split; refusing to resume"
      exit 1
    fi
    rm -f "$manifest.check"
    log "k=$k N=$n manifest verified, resuming"
  else
    split_line=$(./sqcover split "$n" "$k" "$DEPTH" "$manifest") || { log "split failed k=$k"; exit 1; }
    log "k=$k N=$n $split_line"
  fi
  ./sqcover run "$manifest" "$pieces" "$THREADS" 2>> "out/${tag}_run.log"
  run_status=$?
  log "k=$k N=$n $(grep RUNDONE "out/${tag}_run.log" | tail -1) exit=$run_status"
  python3 summary.py "$manifest" "$pieces" > "out/${tag}_summary.txt"
  result=$(tail -1 "out/${tag}_summary.txt")
  log "$result"
  cover=$(echo "$result" | awk '$4 == "COVERS" { print $5 }')
  if [ -n "$cover" ]; then
    log "k=$k N=$n program check: $(./sqcover check "$n" "$k" "$cover")"
    log "k=$k N=$n script check: $(python3 summary.py check "$n" "$k" "$cover")"
  fi
  write_summary
  case "$result" in
    *" INFEASIBLE "* | *" COVERS "*) ;;
    *) log "k=$k N=$n not decided, stopping"; exit 1 ;;
  esac
done
write_summary
log "done"
