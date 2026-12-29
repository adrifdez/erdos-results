#!/bin/bash
set -euo pipefail
if [ $# -lt 6 ]; then
    echo "usage: brutecheck.sh gen brute p q m nmax [mode]" >&2
    exit 2
fi
gen=$1 brute=$2 p=$3 q=$4 m=$5 nmax=$6 mode=${7:-s}
here=$(cd "$(dirname "$0")" && pwd)
dir=$(mktemp -d "${TMPDIR:-/tmp}/bc667.XXXXXX")
trap 'rm -rf "$dir"' EXIT
"$here/cell.sh" "$gen" "$p" "$q" "$m" "$mode" "$nmax" "$dir" 1 1 >/dev/null
"$brute" "$p" "$q" "$m" "$nmax" >"$dir/brute.txt"
status=0
while read -r n labelled; do
    if [ -f "$dir/$n.g6" ]; then
        read -r classes total < <("$gen" autsum "$dir/$n.g6")
    else
        classes=0 total=0
    fi
    if [ "$total" != "$labelled" ]; then
        echo "MISMATCH p=$p q=$q m=$m n=$n brute=$labelled generated=$total classes=$classes"
        status=1
    fi
done <"$dir/brute.txt"
[ "$status" -eq 0 ] && echo "ok p=$p q=$q m=$m mode=$mode n<=$nmax"
exit "$status"
