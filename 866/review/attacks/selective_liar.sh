#!/usr/bin/env bash
set -uo pipefail
root="$1"; tools="$2"; work="$root/work"
mkdir -p "$work/selective"
printf '#!/bin/sh\n/usr/bin/cadical "$@"\ncode=$?\nif [ "$code" = 10 ]; then printf "0\\n" > "$3"; exit 20; fi\nexit $code\n' > "$work/selective/cadical"
chmod +x "$work/selective/cadical"
rm -rf "$work/false"; cp -r "$work/chains/k6" "$work/false"
cp "$work/false/N13_r05.tuples" "$work/false/N13_r06.tuples"
cd "$work"
PATH="$work/selective:$PATH" python3 "$root/ours/certify/check.py" false 6 "$tools" 13 7; echo "exit $?"
