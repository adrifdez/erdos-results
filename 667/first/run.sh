#!/usr/bin/env bash
set -u
cd "$(dirname "$0")"
trap 'trap - TERM INT; kill 0; exit 143' TERM INT
export CADICAL="${CADICAL:-cadical}"
export DRAT_TRIM="${DRAT_TRIM:-drat-trim}"
for tool in "$CADICAL" "$DRAT_TRIM"; do
  if ! command -v "$tool" > /dev/null; then
    echo "missing tool: $tool (set CADICAL and DRAT_TRIM)" >&2
    exit 2
  fi
done
mkdir -p out logs
keep=()
if [ "${KEEP_PROOFS:-0}" = "1" ]; then
  keep=(--keep-proofs)
fi
status=0
python3 drive667.py \
  --root . \
  --pairs "${PAIRS:-5:3-7,6:3-11,7:3-16}" \
  --jobs "${JOBS:-8}" \
  --limit "${CELL_LIMIT:-1200}" \
  --check-limit "${CHECK_LIMIT:-3600}" \
  --max-m "${MAX_M:-40}" \
  --deadline "${DEADLINE:-8400}" \
  --max-clauses "${MAX_CLAUSES:-12000000}" \
  --max-literals "${MAX_LITERALS:-100000000}" \
  --proof-max-mb "${PROOF_MAX_MB:-600}" \
  --keep-proof-mb "${KEEP_PROOF_MB:-20}" \
  "${keep[@]}" 2>&1 | tee logs/drive.log
[ "${PIPESTATUS[0]}" = "0" ] || status=1
python3 check667.py run out logs 2>&1 | tee logs/check.log
[ "${PIPESTATUS[0]}" = "0" ] || status=1
bash controls.sh 2>&1 | tee logs/controls.log
[ "${PIPESTATUS[0]}" = "0" ] || status=1
echo "run.sh exit status $status" | tee -a logs/drive.log
exit "$status"
