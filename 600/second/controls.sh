#!/usr/bin/env bash
set -euo pipefail

here="$(cd "$(dirname "${BASH_SOURCE[0]}")" && pwd)"
cd "$here"
gcc -O2 -march=native -o brute brute.c
mkdir -p controls
python3 controls.py "$@" 2>&1 | tee -a controls/controls.log
