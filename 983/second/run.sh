#!/bin/bash
set -u
cd "$(dirname "$0")"
N=${1:-150}
R=${2:-10}
WORKERS=${3:-4}
mkdir -p rows out
[ -x m983 ] && [ m983 -nt m983.cpp ] || g++ -O2 -march=native -std=c++17 -o m983 m983.cpp || exit 1
seq 1 "$R" | xargs -P "$WORKERS" -I{} sh -c "nice -n 10 ./m983 {} $N rows/row_{}.txt; echo \"row {} exit \$? \$(date -u +%FT%TZ)\" >> rows/run.log"
python3 assemble.py rows out "$N"
