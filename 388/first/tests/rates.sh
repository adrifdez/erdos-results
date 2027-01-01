#!/usr/bin/env bash
source "$(dirname "${BASH_SOURCE[0]}")/common.sh"
[ -x "$work/search" ] || build search

chunk_rates() {
    local name="$1" kind="$2" field="$3"
    python3 - "$work/$name/chunks" "$kind" "$field" <<'PY'
import os, re, sys
folder, kind, field = sys.argv[1:4]
rows = []
for name in sorted(os.listdir(folder)):
    if not name.startswith(kind + "_"):
        continue
    text = open(os.path.join(folder, name)).read()
    stats = dict(re.findall(r"(\w+)=(\S+)", text.split("stats ")[1]))
    rows.append((int(stats[field]), float(stats["seconds"])))
total_n = sum(r[0] for r in rows)
total_s = sum(r[1] for r in rows)
per_chunk = ", ".join(f"{n / s:.3e}/s" for n, s in rows)
print(f"    {kind}: {len(rows)} chunks, {total_n} items, {total_s:.2f} thread-seconds, {total_n / total_s:.4e} items per thread-second ({1e9 * total_s / total_n:.4f} ns/item); per chunk: {per_chunk}")
PY
}

for threads in 1 4; do
    echo "== k = 52 rates with THREADS=$threads on cores $cores; $(date -u +%Y-%m-%dT%H:%M:%SZ); load average $(cut -d' ' -f1-3 /proc/loadavg)"
    name="rates_t$threads"
    params "$name" --k 52 --x1 300000000000000 \
        --sieve-lo 200000000000000 --sieve-hi $((200000000000000 + threads * 200000000000 - 1)) --sieve-chunk 200000000000 \
        --ell-lo 1000000000000 --ell-hi $((1000000000000 + threads * 10000000000 - 1)) --ell-chunk 10000000000
    start=$(date +%s.%N)
    THREADS=$threads search search "$name" all || true
    end=$(date +%s.%N)
    echo "    wall $(python3 -c "print(f'{$end - $start:.1f}')") s"
    chunk_rates "$name" s numbers
    chunk_rates "$name" l tested
done

echo "== k = 52 exact region and the smallest x"
name="rates_low"
params "$name" --k 52 --x1 300000000000000 --sieve-lo 1 --sieve-hi 100000000000 --sieve-chunk 25000000000 \
    --ell-lo 1 --ell-hi 2000000 --ell-chunk 2000000
THREADS=4 search search "$name" all || true
grep -E '^(ell tested|ell cpu|window hits|sieve survivors|sieve cpu)' "$work/$name.summary.txt" | sed 's/^/    /'
grep -h 'stats tested' "$work/$name/chunks/"l_*.txt | sed 's/^/    /'
