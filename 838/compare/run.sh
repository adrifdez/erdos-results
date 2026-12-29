set -e
HERE=$(cd "$(dirname "$0")" && pwd)
ROOT=$(dirname "$HERE")
TS=${TS-nice -n 10}
WORK=${WORK:-$(mktemp -d)}
cd "$WORK"
xz -dc "$ROOT/data/first/n15_t1166_size14.txt.xz" | awk '{print $3}' > p1.bits
xz -dc "$ROOT/data/second/n15_t1166/kept_14.txt.xz" > p2.bits
split -n l/4 -d p1.bits p1part.
for f in p1part.0*; do $TS python3 "$ROOT/second/canon.py" $f > $f.canon 2> $f.err & done
wait
sort -u p1part.0*.canon > p1.canon
sort -u p2.bits > p2.sorted
wc -l p1.canon p2.sorted
cmp p1.canon p2.sorted && echo SAME_CANONICAL_SETS
split -n l/4 -d p1.bits s1part.
split -n l/4 -d p2.bits s2part.
for f in s1part.0*; do $TS python3 "$HERE/signature.py" 14 < $f > $f.sig & done
wait
for f in s2part.0*; do $TS python3 "$HERE/signature.py" 14 < $f > $f.sig & done
wait
python3 - <<'PY'
from collections import Counter
import glob
def load(prefix):
    c = Counter()
    for f in glob.glob(prefix + '*.sig'):
        for line in open(f):
            *key, n = line.split()
            c[tuple(key)] += int(n)
    return c
a, b = load('s1part.'), load('s2part.')
print('signature classes', len(a), len(b), 'equal multisets' if a == b else 'DIFFERENT')
PY
echo done
