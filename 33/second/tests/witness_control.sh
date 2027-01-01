#!/bin/bash
set -u
sq2=$1
check=$2
witnesses=$3
log=$4
tmp=$(mktemp -d)
failures=0
: > "$log"
grep -v '^#' "$witnesses" | awk 'NF == 3' > "$tmp/good.txt"
awk '{n = split($3, a, ","); s = ""; for (i = 1; i < n; i++) s = s (i > 1 ? "," : "") a[i]; print $1, $2, s}' "$tmp/good.txt" > "$tmp/drop_last.txt"
awk '{print $1, $2 + 1, $3}' "$tmp/good.txt" > "$tmp/one_more.txt"
awk '{print $1 - 1, $2, $3}' "$tmp/good.txt" > "$tmp/k_too_small.txt"
awk '{n = split($3, a, ","); a[1] = a[1] + 1; s = a[1]; for (i = 2; i <= n; i++) s = s "," a[i]; print $1, $2, s}' "$tmp/good.txt" > "$tmp/shift_first.txt"
for kind in good drop_last one_more k_too_small shift_first; do
    if [ "$kind" = good ]; then want=VALID; else want=INVALID; fi
    while read -r k n set; do
        a=$("$sq2" verify "$k" "$n" "$set" | awk '{print $1}')
        b=$(python3 "$check" <(echo "$k $n $set") | awk '{print $1}')
        verdict=ok
        [ "$a" = "$want" ] || verdict=FAIL
        [ "$b" = "$want" ] || verdict=FAIL
        [ "$verdict" = ok ] || failures=$((failures + 1))
        echo "$kind k=$k N=$n want=$want sq2=$a check.py=$b $verdict" >> "$log"
    done < "$tmp/$kind.txt"
done
rm -rf "$tmp"
echo "failures=$failures" >> "$log"
cat "$log"
[ "$failures" -eq 0 ] && echo "WITNESS CONTROL PASSED" || { echo "WITNESS CONTROL FAILED"; exit 1; }
