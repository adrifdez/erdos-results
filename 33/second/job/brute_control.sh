#!/bin/bash
set -u
sq2=$1
brute=$2
maxn=$3
log=$4
tmp=$(mktemp -d)
"$brute" "$maxn" > "$tmp/brute.txt"
: > "$tmp/sq2.txt"
for n in $(seq 0 "$maxn"); do
    k=1
    while :; do
        if [ "$k" -gt $((n + 1)) ]; then
            echo "ERROR N=$n: no cover found up to k=$k"
            k=-1
            break
        fi
        line=$("$sq2" run "$k" "$n" 1 4 - cachebits=16 2>/dev/null | grep '^RESULT')
        case "$line" in
            *COVERS*) break ;;
            *INFEASIBLE*) k=$((k + 1)) ;;
            *) echo "ERROR N=$n k=$k: $line"; k=-1; break ;;
        esac
    done
    echo "$n $k" >> "$tmp/sq2.txt"
done
mismatch=0
{
    echo "N q_brute q_sq2 brute_witness"
    while read -r n qb wb; do
        qs=$(awk -v n="$n" '$1 == n {print $2}' "$tmp/sq2.txt")
        flag=""
        if [ "$qb" != "$qs" ]; then
            flag=" MISMATCH"
            mismatch=$((mismatch + 1))
        fi
        echo "$n $qb $qs $wb$flag"
    done < "$tmp/brute.txt"
    rows=$(wc -l < "$tmp/brute.txt")
    echo "rows=$rows mismatches=$mismatch"
} > "$log"
rows=$(wc -l < "$tmp/brute.txt")
rm -rf "$tmp"
if [ "$mismatch" -ne 0 ] || [ "$rows" -ne $((maxn + 1)) ]; then
    echo "BRUTE CONTROL FAILED ($mismatch mismatches, $rows rows)"
    exit 1
fi
echo "BRUTE CONTROL PASSED N=0..$maxn"
