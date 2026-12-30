# Measured times, program 1

Compute machine (AMD EPYC 7502P), 2026-12-30, binary built with `g++ -O3 -march=native`, every run under `taskset -c 0-7 nice -n 10`, no other load. Wall and CPU from `/usr/bin/time`; per-stage times from the record itself. Raw outputs are in `measure/`.

## N = 100

| Threads | Wall | CPU | Sets checked | Nodes | Max nodes per set | CPU per set, final pass | CPU per set, whole run |
|---|---|---|---|---|---|---|---|
| 1 | 1.62 s | 1.62 s | 280 447 | 1 718 273 | 137 711 | 4.25 µs | 5.8 µs |
| 2 | 1.05 s | 1.66 s | 280 447 | 1 718 273 | 137 711 | 4.4 µs | 5.9 µs |

Stages (1 thread): finding the upper bound U, 0.42 s (one thread in every case: 159 candidate sets with a node limit; U came out equal to μ(100) at once); enumerating the 280 447 maximal sets with Σ 1/p < U, 0.016 s; deciding them, 1.19 s. One pass. Result μ(100) = 1.243993671637, without 2 and 17, the published value and set.

All 280 447 sets checked are the maximal sets with Σ 1/p < μ(100). This number equals the published count (Martini, `checked`).

## Sample points in the target range (2 threads)

These are development runs for timing only. Their values have not been reviewed and the second program has not seen them.

| N | Wall | CPU | Passes | Sets checked | Maximal sets, final pass | Max nodes per set | CPU per set, final pass | U from the heuristic stage |
|---|---|---|---|---|---|---|---|---|
| 101 | 0.78 s | 1.26 s | 1 | 543 926 | 543 926 | 39 556 | 1.8 µs | = μ |
| 107 | 1.17 s | 2.06 s | 1 | 2 109 830 | 2 109 830 | 35 841 | 0.85 µs | = μ |
| 112 | 3.56 s | 5.75 s | 2 | 4 073 370 | 4 073 362 | 364 605 | 1.0 µs | 1.2178 > μ |
| 113 | 6.05 s | 11.16 s | 1 | 7 964 184 | 7 964 184 | 195 463 | 1.3 µs | = μ |
| 120 | 9.35 s | 15.58 s | 2 | 7 841 810 | 7 841 806 | 1 059 605 | 1.5 µs | 1.2616 > μ |
| 126 | 38.19 s | 69.92 s | 3 | 7 489 952 | 7 489 924 | 2 526 942 | 5.6 µs | 1.2910 > μ |

When the heuristic U is above μ, the passes before the last one stop at the first covering they find; they check few sets (4 to 24) but those are coverings, which cost the most nodes (at N = 126 the first two passes took 24 of the 70 CPU-s). The single-threaded parts per N are the heuristic stage (0.1 to 2.5 s) and the enumeration (under 0.6 s per pass).

The primes ≤ 126 are the primes ≤ 113, so N = 113…126 all have 30 primes and between 7.4 and 8 million maximal sets in the final pass.

## Estimates

| Range | CPU (estimate) | Wall, 2 threads | Wall, 8 threads |
|---|---|---|---|
| 101…112 | about 40 CPU-s (between 20 and 80) | about 30 s | about 15 s |
| 113…126 | about 420 CPU-s (between 150 and 1000) | about 4 min (1.5 to 9) | about 1.5 to 2 min (at most about 4) |

How: 101…112 interpolate the measured 1.3, 2.1 and 5.8 CPU-s at N = 101, 107 and 112; 113…126 take 10 to 70 CPU-s per N, from the measured 11, 16 and 70 CPU-s at N = 113, 120 and 126 (the spread comes mainly from the number of passes). With 8 threads the wall time is not CPU/8: the heuristic stage, the enumeration and the search for a covering in a single hard set run on one thread. In the short lane, where 8 threads give about 5.5 cores when the long lane is busy, add about 40 %.

The controls (`controls.py`, run by `run.sh` before the target) took 402 s wall with 2 threads (264 controls, all passed; log in `measure/controls_2threads.log`). With 8 threads they should take about 3 minutes: the Python brute force (about 40 s) runs on one thread, the rest (SAT for N = 21…36, the three-engine crosschecks and the boundary walks, about 450 CPU-s in all) runs in parallel.

So `THREADS=8 ./run.sh` for 101…126, controls included, should take about 5 to 7 minutes, well under the 20-minute target. Not measured as a whole: the full range has not been run.
