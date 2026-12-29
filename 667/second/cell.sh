#!/bin/bash
set -euo pipefail
if [ $# -lt 7 ]; then
    echo "usage: cell.sh gen p q m mode nmax dir [procs] [paranoid]" >&2
    exit 2
fi
gen=$1 p=$2 q=$3 m=$4 mode=$5 nmax=$6 dir=$7 procs=${8:-1} paranoid=${9:-0}
here=$(cd "$(dirname "$0")" && pwd)
mkdir -p "$dir"
echo "@" >"$dir/1.g6"
counts="1"
for ((n = 2; n <= nmax; n++)); do
    c=$("$here/level.sh" "$gen" "$p" "$q" "$m" "$mode" "$dir" "$n" "$procs" "$paranoid")
    counts="$counts $c"
    [ "$c" -eq 0 ] && break
done
echo "$counts"
