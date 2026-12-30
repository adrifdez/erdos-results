# Measured times (program 2)

All runs on the compute machine, shared with other jobs at the time (load average 12–25 on 28 usable cores), pinned to cores 0–7 with `taskset -c 0-7 nice -n 10`, **2 threads**. CPU is user + system time of the process; with 2 threads CPU ≈ 1.7–1.9 × wall.

"Sets checked" is the number of exhaustive searches, one per set S of small primes (2p ≤ N) searched; each search covers every P = S ∪ L with L any set of large primes at once (README, Lemma 4), so it is not comparable with counts of maximal sets P.

## N = 100

| run | wall | CPU | sets visited | sets checked | search nodes | CPU per set checked | wall per set checked |
|---|---|---|---|---|---|---|---|
| fresh: `./mu1200 --N 100 --threads 2` (no seed, no reuse, no probes; inside the controls) | 66.3 s | 112.7 s | 8287 | 4062 | 111.8 M | 27.7 ms | 16.3 ms |
| production path (`driver.py`: seed and map of N = 99, probes), run t4 | 40.5 s | 80.8 s | 8287 | 4113 | 87.9 M | 19.7 ms | 9.8 ms |
| same, inside the controls (machine busier) | 58.8 s | 88.4 s | 8287 | 4113 | 88.0 M | 21.5 ms | 14.3 ms |

The fresh run spends 2.6 s on the short searches that give the first bound U0 = 1.279561387095; the rest is the exhaustive search, of which 631 sets are refuted (no covering at all with those small primes).

N = 2 … 100 along the production path: 177 s CPU (run t4), 190 s CPU / 132 s wall (inside the controls).

## N = 101 … 112, measured (production path, 2 threads, run t4)

| N | μ(N) | omitted | U0 from | probe passes | sets checked | refuted | nodes (M) | CPU s | wall s | CPU per set (ms) |
|---|---|---|---|---|---|---|---|---|---|---|
| 101 | 1.221809100239 | 2, 11 | seed-shifted | 0 | 4464 | 673 | 57.1 | 60.2 | 30.2 | 13.5 |
| 102 | 1.221809100239 | 2, 11 | seed | 0 | 0 | 0 | 0 | 0.0 | 0.0 | – |
| 103 | 1.211021093468 | 2, 13, 29 | seed-shifted | 0 | 4790 | 679 | 145.6 | 188.7 | 94.4 | 39.4 |
| 104 | 1.213245787573 | 2, 13, 31 | seed-extended | 1 | 4156 | 71 | 14.4 | 25.5 | 12.8 | 6.1 |
| 105 | 1.222248038135 | 2, 13, 43 | seed-extended | 3 | 4394 | 270 | 293.0 | 406.3 | 206.1 | 92.5 |
| 106 | 1.229120640980 | 2, 17, 29 | phase1 | 2 | 7815 | 707 | 299.3 | 276.0 | 147.7 | 35.3 |
| 107 | 1.188915580547 | 2, 7 | seed-shifted | 0 | 9280 | 1282 | 341.0 | 371.9 | 189.5 | 40.1 |
| 108 | 1.220366887861 | 2, 13, 29 | phase1 | 3 | 9116 | 1189 | 1040.0 | 1237.3 | 671.5 | 135.7 |
| 109 | 1.198089892474 | 2, 7 | phase1 | 0 | 9722 | 1282 | 892.4 | 1224.5 | 657.0 | 126.0 |
| 110 | 1.198089892474 | 2, 7 | seed | 0 | 0 | 0 | 0 | 0.1 | 0.1 | – |
| 111 | 1.198089892474 | 2, 7 | seed-shifted | 0 | 0 | 0 | 0 | 0.1 | 0.1 | – |
| 112 | 1.198089892474 | 2, 7 | seed-shifted | 0 | 0 | 0 | 0 | 0.1 | 0.1 | – |
| **total** | | | | | 53 737 | | 3083 | **3791** | **2009** | |

These values are this program's output only; they still have to be compared with program 1. All witnesses pass `check_witness.py`.

Notes:

- N = 102, 110, 111, 112 cost nothing: the witness of N − 1 (as is or shifted by one) covers [1, N], and for composite N every set S already has a proved bound ≥ μ(N − 1) or a refutation from N − 1 (Lemma 7), so no search is needed.
- At N = 106 the prime 53 becomes small (2 · 53 = 106) and the tree of sets S doubles (2^16 subsets); sets checked go from ≈ 4 400 to ≈ 8 000–9 700.
- The expensive cases are those where μ moves far from μ(N − 1): N = 105 (+0.009), N = 108 (+0.031 after the drop at 107) and the primes. At N = 108 the probes are not the cost: the same N without probes (`--seed` of 107, `--load-map` of 107, no `--caps`) took 1285.9 s CPU / 735 s wall, 999 M nodes, 8883 sets, the same μ and the same optimal set. The time is the exhaustive search itself at U = μ(108), about 1 200 of whose sets are refutations.

## Estimate for N = 101 … 112 with 8 or 20 threads

The CPU time is the stable quantity: 3 791 s for 101 … 112. With 8 threads, at the 2-thread efficiency seen here (CPU/wall ≈ 1.9 per 2 threads), wall ≈ 3 791 / (8 × 0.9) ≈ 530 s, so **about 9–12 minutes**; with 20 threads ≈ 3 791 / 18 ≈ 210 s, **about 4–5 minutes** (efficiency above 2 threads not measured). `run.sh` recomputes N = 100 first (≈ 80 CPU s). The controls that `run.sh` runs before the target took 9.5 minutes with 2 threads (two driver runs, the 8 `--upper` runs, and the Python brute force for N ≤ 28, which is single-threaded and takes ≈ 100 s); with 8–20 threads expect 3–6 minutes. Total for `THREADS=8 LAST=112 ./run.sh`: about 15–20 minutes on a machine as loaded as during these tests.

## Estimate for N = 113 … 126

This section is an **extrapolation**, not a measurement, except for one lower bound.

Measured lower bound: N = 113 alone (seed = witness of 112, 2 threads) was stopped unfinished after **3 554 s wall and 7 054 s CPU**. So 113 costs more than 7 000 CPU s, at least 6 times N = 109.

Growth seen so far: primes 101, 103, 107, 109, 113 cost 60, 189, 372, 1 225, > 7 054 CPU s; composites cost 0 when the witness of N − 1 still covers [1, N] (102, 110, 111, 112) and 25–1 240 CPU s when μ moves (104, 105, 106, 108). In 113 … 126 there is one prime (113) and 13 composites; the tree of sets S doubles twice more (59 becomes small at N = 118, 61 at N = 122).

Assumptions: 113 costs 10 000–30 000 CPU s (from the trend 372 → 1 225 → > 7 054); among the 13 composites, 4 to 7 need a real search, at 1 500–10 000 CPU s each (108 cost 1 240 with 2^16 sets; ×2 per doubling of the tree, ×1.5–3 for the larger N), the rest cost nothing.

| | CPU (estimate) | wall at 8 threads | wall at 20 threads |
|---|---|---|---|
| 101 … 112 (measured CPU) | 3 791 s | ≈ 9–12 min | ≈ 4–5 min |
| 113 | 10 000–30 000 s | 0.4–1.2 h | 10–30 min |
| 114 … 126 | 6 000–70 000 s | 0.25–2.7 h | 6–65 min |
| **113 … 126** | **16 000–100 000 s (4.5–28 CPU hours)** | **0.6–4 h** | **15–95 min** |

Wall times assume 90 % parallel efficiency (measured 85–95 % with 2 threads on the shared machine; not measured above 2 threads). An interrupted N restarts from its beginning, so stopping in the middle of 113 loses up to its whole cost; finished N are kept.

## How to reproduce these numbers

```sh
./mu1200 --N 100 --threads 2
python3 driver.py --from 2 --to 112 --out t4/run.jsonl --state t4/state --threads 2
python3 table.py t4/run.jsonl
```
