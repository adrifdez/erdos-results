# Measured times (program 1)

Machine: the compute VM (AMD EPYC 7502P, 2.5 GHz, Zen 2), shared with other jobs during the measurements. Build:
`g++ -O2 -march=native`. CPU seconds are the per-thread CPU times written in each piece file, summed. Every run below
used 2 threads, prefixed with `taskset -c 0-7 nice -n 10`.

## n = 27 and 28, full periods (from the control run)

Λ(27) = Λ(28) = 80 313 433 200 windows per sweep, 1080 pieces of 74 364 290 starts.

| n | t | deficient | CPU s | wall s (2 threads) | ns per window |
|---|---|---|---|---|---|
| 27 | 61 | 3 876 | 633.3 | – | 7.89 |
| 27 | 62 | 1 292 | 632.4 | 350.5 | 7.87 |
| 27 | 63 | 0 | 604.9 | 335.2 | 7.53 |
| 28 | 64 | 82 688 | 663.5 | – | 8.26 |
| 28 | 65 | 41 344 | 669.2 | 365.4 | 8.33 |
| 28 | 66 | 0 | 625.7 | 346.9 | 7.79 |

Smaller n (same run, `logs/controls_20261230T183057Z_2threads.log`): n = 25 and 26 take 190–235 CPU s per full period
(7.2–8.7 ns per window); n = 23 and 24 about 45 CPU s. The whole control suite took 3148 s of wall time with 2 threads.

## n = 29 and 30, sample of production pieces

Four of the 1080 production pieces (indices 0, 1, 540, 541; 8 626 257 640 starts in all), run with the production
binary and plan:

```
./sweep711 sweep N T out/measure/nN_tT --threads 2 --pieces 1080 --first 0 --last 1
./sweep711 sweep N T out/measure/nN_tT --threads 2 --pieces 1080 --first 540 --last 541
```

| n | t | deficient in the sample | CPU s | ns per window |
|---|---|---|---|---|
| 29 | 68 | 476 | 68.8 | 7.98 |
| 29 | 69 | 0 | 67.1 | 7.78 |
| 29 | 70 | 0 | 65.5 | 7.60 |
| 30 | 68 | 476 | 78.1 | 9.05 |
| 30 | 69 | 0 | 75.8 | 8.79 |
| 30 | 70 | 0 | 73.7 | 8.54 |

These are counts on a sample, not results.

## Estimate for the production run

Λ(29) = Λ(30) = 2 329 089 562 800 = 29 · Λ(28). CPU hours per full sweep = (ns per window) · Λ / 3.6·10¹²:

| n | t | CPU hours, from the n = 29, 30 sample | CPU hours, from n = 28 × 29 |
|---|---|---|---|
| 29 | 68 | 5.2 | 5.4 (from t = 65) |
| 29 | 69 | 5.0 | 5.0 (from t = 66) |
| 29 | 70 | 4.9 | – |
| 30 | 68 | 5.9 | – |
| 30 | 69 | 5.7 | – |
| 30 | 70 | 5.5 | – |

The two columns agree to within 5 %. The default production (`production.py`) runs, for each n, the sweep at t = 68,
the extension (seconds: it only decides the listed windows), and confirmation sweeps at the largest deficient length if
it is above 68 and at the first empty length.

- If the largest deficient length is 68 for both n: 5.2 + 5.0 + 5.9 + 5.7 ≈ 22 CPU hours, about 47 minutes of wall time
  with 28 threads (the pieces scale almost linearly: wall/CPU was 1.00–1.07 with 2 threads on a loaded machine).
- Each extra deficient length adds one confirmation sweep, about 5–6 CPU hours (≈ 12 minutes with 28 threads).
- With `CONFIRM=0` only the two t = 68 sweeps run: about 11 CPU hours, ≈ 24 minutes with 28 threads.

Memory is negligible (a few MB per thread plus the list of deficient starts).
