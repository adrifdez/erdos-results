#!/bin/bash
set -uo pipefail
cd "$(dirname "$0")/.."
export THREADS=${THREADS:-4}
tests/build.sh
tests/runge_controls.sh
tests/sieve_small.sh
tests/sieve_direct.sh
tests/lloop_reference.sh
python3 tests/planted.py
tests/full_controls.sh
tests/referee_params.sh
tests/broken.sh
tests/rates.sh
tests/resume.sh
tests/tamper.sh
