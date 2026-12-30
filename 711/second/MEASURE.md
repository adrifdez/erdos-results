# Measured times and estimate for n = 29 and 30

All times on the compute machine (AMD EPYC 7502P), `taskset -c 0-7 nice -n 10`, 2 worker processes
(`THREADS=2`), with other jobs running on the machine (load average 9–12 on 32 cores). "CPU" is the sum of the
per-piece times reported by the program (each piece is a single-threaded process, so this is its CPU time); "wall"
is the elapsed time of the whole sweep. Source: `controls/timings.json`, `controls/sample_timings.json`,
`controls/controls.log` (final control run, started from a fresh copy of this folder with
`THREADS=2 ONLY_CONTROLS=1 ./run.sh`). Build: `g++ -O3 -march=native`.

## Full sweeps at n = 27 and 28 (one length each, 2 threads)

| n | t | windows (= Λ) | deficient | wall | CPU | CPU per window |
|---|---|---|---|---|---|---|
| 27 | 62 | 80 313 433 200 | 1292 | 35.0 s | 68.2 s | 0.85 ns |
| 27 | 63 | 80 313 433 200 | 0 | 33.4 s | 65.0 s | 0.81 ns |
| 28 | 65 | 80 313 433 200 | 41 344 | 33.2 s | 64.7 s | 0.81 ns |
| 28 | 66 | 80 313 433 200 | 0 | 32.1 s | 62.4 s | 0.78 ns |

The time includes the fresh exact re-check of every deficient window and the obstacle output. For comparison, the
same sweeps with the program before the O(1) loss table of lemma 7 took 105.6 s (n = 27) and 102.2 s (n = 28) of
CPU, and the generic path without the penultimate fast path (`--generic`) is 5–7 times slower (n = 25: 23.7 s
against 161.2 s; n = 26: 24.4 s against 165.7 s), with identical lists.

## Direct measurement at n = 29 and 30 (2 of the 240 production pieces)

Each piece holds 315 core residues, 9 704 539 845 windows. These are timing samples kept in
`controls/samples/`; they are not the production run.

| n | t | piece 53 | piece 152 | mean per piece | × 240 pieces | CPU per window |
|---|---|---|---|---|---|---|
| 29 | 68 | 6.45 s | 6.63 s | 6.54 s | 1570 s = 0.44 h | 0.67 ns |
| 29 | 69 | 6.09 s | 6.21 s | 6.15 s | 1476 s = 0.41 h | 0.63 ns |
| 30 | 68 | 7.42 s | 7.88 s | 7.65 s | 1836 s = 0.51 h | 0.79 ns |
| 30 | 69 | 6.88 s | 7.18 s | 7.03 s | 1687 s = 0.47 h | 0.72 ns |

## Extrapolation

- From n = 27, 28: Λ(29) = 29 Λ(28), so at the same cost per window one length costs 29 × 65–68 s ≈ 1900–2000 s
  ≈ 0.55 CPU-h. This is an upper estimate: for n ≥ 29 the leaf prime is 29 instead of 23, so each leaf fold decides
  29 windows instead of 23 and the cost per window drops, as the direct samples show.
- From the direct samples (preferred): one full sweep costs about **0.44 CPU-h (n = 29) and 0.51 CPU-h (n = 30)**
  at t = 68, slightly less at t = 69. The pieces have equal size and the samples from two distant pieces agree to
  within 7 %, so the variation between pieces is small.

## Estimate for the production run

`production.py` sweeps every length from t = 68 until the first length with no deficient window, for n = 29 and then
n = 30, and derives each length from the previous one as a cross-check (lemma 9; seconds).

- Each full sweep: ≈ 0.45 CPU-h (n = 29) and ≈ 0.5 CPU-h (n = 30).
- If, for both n, t = 69 is the first length with no deficient window, the whole target is 4 sweeps ≈ **1.9 CPU-h**;
  every further deficient length adds ≈ 0.45–0.5 CPU-h for that n. With `DERIVE_ONLY=1` only t = 68 is swept for each
  n: ≈ **0.95 CPU-h** in all, and the higher lengths cost seconds.
- With `THREADS=28`: 240 pieces of 6–8 s each, about 9 rounds, i.e. ≈ 1–2 minutes of wall time per sweep, plus the
  merge of the lists (`summarize.py`, seconds to a minute for ~10⁶ lines). Memory is below 100 MB per process; the
  output at t = 68 is about 90 MB per n (one line per deficient window with its obstacles, judging from the two
  sample pieces, which held 3553 deficient windows each at t = 68).
