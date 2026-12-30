# Measured times and the estimate for k = 16, N = 1272

Machine: the compute VM (AMD EPYC 7502P), shared with other jobs; every run below used 2 threads
under `taskset -c 0-7 nice -n 10`. CPU seconds are the sums of the per-piece times reported by the
program; wall seconds include listing the pieces and the driver. Raw data: `measure.json`,
`measure_sample.json`, `controls_report.json`.

## k = 13, 14, 15 at N = M(k) + 1 (complete runs, result "none")

| k | N | pieces | outer nodes | inner nodes | outer leaves | CPU s | wall s (2 threads) |
|---|---|---|---|---|---|---|---|
| 13 | 592 | 5 284 | 260 714 | 18 787 | 16 537 | 0.33 | 2.3 |
| 14 | 803 | 9 282 | 3 305 006 | 1 557 595 | 1 387 703 | 8.8 | 7.6 |
| 15 | 959 | 11 966 | 6 893 760 | 185 955 | 169 249 | 13.4 | 10.5 |

The k = 15 run was repeated (measure, controls, the `run.sh` end-to-end test): 13.42, 13.42 and
13.36 CPU s, with identical node counts. A run stopped after 4 s and resumed gave the same totals
(13.38 CPU s, no piece recorded twice).
Single-process `split32 decide` (no pieces): 0.36 s, 8.4 s and 13.4 s.

For comparison, the published exhaustion of k = 15 (Txena, `verify_lb6.cpp`) reports 193 548 373
nodes and about 20 CPU minutes.

## Extrapolation to k = 16, N = 1272

**From the trend k = 13, 14, 15.** The CPU time grows by 26.6× from 13 to 14 and by 1.5× from 14
to 15, so the trend is irregular (it depends on how far M(k) + 1 is from the typical reach). The
geometric mean growth 6.4× per step gives 13.4 × 6.4 ≈ 85 CPU s; the last step alone gives ≈ 20 CPU s.
Neither is reliable.

**From a random sample of the target's own pieces (the method used for the estimate).** The target
was not run. Its pieces at depth 5 were listed and random samples were run with persistent workers:

| split j | pieces at depth 5 | sampled | sample CPU s | estimated CPU s | estimated nodes |
|---|---|---|---|---|---|
| 8 (seed 11) | 80 405 | 1 608 (2 %) | 5.57 | 278 | 1.34 × 10^8 |
| 8 (seed 12) | 80 405 | 1 608 (2 %) | 4.90 | 245 | 1.22 × 10^8 |
| 7 | 9 117 | 455 (5 %) | 0.27 | 5.5 | 1.3 × 10^6 |
| 9 | 2 901 | 145 (5 %) | 0.47 | 9.4 | 1.9 × 10^6 |
| 6 | 314 | 15 | 0.008 | 0.2 | 2 × 10^4 |
| 10 | 287 | 14 | 0.011 | 0.2 | 2 × 10^4 |

The other splits (j ≤ 5, j ≥ 11) are cut within a few hundred nodes. The largest sampled piece took
1.2 s. No sampled piece found a cover.

**Cross-check.** The must-succeed control k = 16, N = 1271 processed 3 520 of the 3 687 depth-4
pieces of split 8 before reaching the published witness: 176 CPU s, 8.8 × 10^7 nodes. Its outer side
(odd n ≤ 1271) is the same as for N = 1272.

**Estimate: about 300 CPU s (0.08 CPU hours) for k = 16, N = 1272**, i.e. about 40 s of wall time
with 8 threads or 15 s with 28, plus a few seconds of piece listing. Allowing a factor 10 for a
heavy tail that the samples missed, it stays under 1 CPU hour. If N = 1272 were covered, each
further N costs about the same.

The controls of `run.sh` take about 3.5 minutes of wall time with 2 threads, most of it in the
must-succeed runs k = 16 at N = 1270 (107 CPU s) and N = 1271 (176 CPU s).
