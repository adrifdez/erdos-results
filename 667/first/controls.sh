#!/usr/bin/env bash
set -u
cd "$(dirname "$0")"
export CADICAL="${CADICAL:-cadical}"
export DRAT_TRIM="${DRAT_TRIM:-drat-trim}"
rm -rf "${CONTROLS_ROOT:-controls}"
python3 controls667.py --root "${CONTROLS_ROOT:-controls}" --only "${CONTROLS_ONLY:-validation,flips,proofs,units,brute,fixed}" "$@"
