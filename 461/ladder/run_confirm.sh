#!/usr/bin/env bash
set -euo pipefail
cd "$(dirname "$0")"
gcc -O3 -march=native -Wall -Wextra -o dfs461 dfs461.c
gcc -O3 -march=native -Wall -Wextra -o part461 part461.c
sha256sum dfs461.c part461.c ladder.py confirm.py out/state.jsonl > out/sources.sha256
python3 -I confirm.py 4
echo confirm done
