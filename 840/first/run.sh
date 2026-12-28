#!/bin/bash
set -u
cd "$(dirname "$0")" || exit 1
THREADS=${THREADS:-8}
KMAX=${KMAX:-13}
DIAMETER_LIMITS=${DIAMETER_LIMITS:-}
CERTIFY=${CERTIFY:-1}
CERTIFY_LIMIT=${CERTIFY_LIMIT:-900}
CERTIFY_ARCHIVE=${CERTIFY_ARCHIVE:-0}
CERTIFY_MAX_THRESHOLD=${CERTIFY_MAX_THRESHOLD:-"10:40 11:45 12:49 13:50"}
CADICAL=${CADICAL:-cadical}
DRAT_TRIM=${DRAT_TRIM:-drat-trim}
export CADICAL DRAT_TRIM THREADS
mkdir -p bin out ckpt logs

if [ ! -x bin/s840 ] || [ s840.c -nt bin/s840 ]; then
  gcc -O3 -march=native -Wall -Wextra -o bin/s840.tmp s840.c -lpthread || exit 1
  mv bin/s840.tmp bin/s840
fi

echo "start $(date -u +%FT%TZ) threads=$THREADS kmax=$KMAX limits=${DIAMETER_LIMITS:-none}"
bin/s840 columns "$KMAX" ckpt out "$THREADS" $DIAMETER_LIMITS 2>> logs/progress.log
search_status=$?
echo "branch and bound finished $(date -u +%FT%TZ) status=$search_status"
[ "$search_status" -eq 0 ] || exit 1

cut_option=""
[ -n "$DIAMETER_LIMITS" ] && cut_option="--allow-cut"
python3 check_witness.py out --validate $cut_option > logs/check.txt
check_status=$?
grep -E '^(PASS|FAIL|SKIP|RESULT)' logs/check.txt

bash controls.sh > logs/controls.txt 2>&1
controls_status=$?
tail -n 1 logs/controls.txt

certify_status=0
if [ "$CERTIFY" = 1 ] && command -v "$CADICAL" > /dev/null && command -v "$DRAT_TRIM" > /dev/null; then
  for entry in $CERTIFY_MAX_THRESHOLD; do
    k=${entry%%:*}
    top=${entry##*:}
    [ "$k" -le "$KMAX" ] && [ -f "out/k$k.txt" ] || continue
    archive=""
    [ "$CERTIFY_ARCHIVE" = 1 ] && archive="certificates/k$k"
    python3 certify_thresholds.py out "$k" work/cert --split second --limit "$CERTIFY_LIMIT" --jobs "$THREADS" \
      --max-threshold "$top" --archive "$archive" --detail "logs/drat_k$k.detail" \
      --summary "logs/drat_k$k.summary" --sat-companions > "logs/drat_k$k.txt" 2>&1 || certify_status=1
    cat "logs/drat_k$k.txt"
  done
fi

echo "end $(date -u +%FT%TZ) check=$check_status controls=$controls_status certify=$certify_status"
[ "$check_status" -eq 0 ] && [ "$controls_status" -eq 0 ] && [ "$certify_status" -eq 0 ]
