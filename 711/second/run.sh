#!/usr/bin/env bash
set -euo pipefail
here="$(cd "$(dirname "${BASH_SOURCE[0]}")" && pwd)"
export THREADS="${THREADS:-8}"
mkdir -p "$here/build"
g++ -O3 -march=native -std=c++17 -Wall -Wextra -o "$here/build/sweep711" "$here/sweep711.cpp"
export BIN="$here/build/sweep711"
if [ "${SKIP_CONTROLS:-0}" != 1 ]; then
  python3 "$here/controls.py"
fi
if [ "${ONLY_CONTROLS:-0}" != 1 ]; then
  python3 "$here/production.py"
fi
