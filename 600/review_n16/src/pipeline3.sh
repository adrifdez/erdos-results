#!/bin/bash
cd "${REF600_DIR:-.}"
while ! grep -q "PIPELINE2 DONE" logs/pipeline.log; do sleep 15; done
SEARCH_SECONDS=1200 ./anneal_campaign.sh
start=$(date +%s)
summary=$(taskset -c 0-7 nice -n 10 timeout 3600 python3 sat600_v3.py --n 16 --k 3 --m 65 --deltas 11,10,9 --mode degseq --out logs/runs/n16_k3_m65_degseq_D9-11.jsonl --workdir work | tail -1)
echo "$(date -u +%FT%TZ) n16_k3_m65_degseq_D9-11 wall=$(( $(date +%s) - start ))s $summary" >> logs/pipeline.log
echo "$(date -u +%FT%TZ) PIPELINE3 DONE" >> logs/pipeline.log
