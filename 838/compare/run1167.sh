set -e
xz -dc p1_14_1167.xz | awk '{print $3}' > q1.bits
xz -dc p2_14_1167.xz > q2.bits
split -n l/4 -d q1.bits q1part.
for f in q1part.0*; do python3 canon.py $f > $f.canon 2> $f.err & done
wait
sort -u q1part.0*.canon > q1.canon
sort -u q2.bits > q2.sorted
wc -l q1.canon q2.sorted
cmp q1.canon q2.sorted && echo SAME_CANONICAL_SETS_T1167
