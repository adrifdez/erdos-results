set -euo pipefail
export LC_ALL=C
R="taskset -c 0-7 nice -n 10"
$R ../strip 22 4 6 "$1" < ../../scratch627/r45_24.g6 > pairs22
good1=0; good2=0; total=0; out1=0; out2=0
while read -r base target; do
  total=$((total + 1))
  want="$(nauty-labelg -q <<< "$target")"
  echo "$base" > base.g6
  $R ../pipe/finish base.g6 4 4 6 1 2> /dev/null | nauty-labelg -q | sort -u > f1
  $R ../second/bin/extend_by_independent_set --maximal --size 4 --min-chi 6 --max-alpha 4 < base.g6 2> /dev/null | nauty-labelg -q | sort -u > f2
  if grep -qxF -- "$want" f1; then good1=$((good1 + 1)); fi
  if grep -qxF -- "$want" f2; then good2=$((good2 + 1)); fi
  cmp f1 f2
  out1=$((out1 + $(wc -l < f1))); out2=$((out2 + $(wc -l < f2)))
done < pairs22
echo "targets $total first recovers $good1 second recovers $good2 outputs $out1 $out2"
