# Measured times and the estimate for k = 16, N = 1272

Machine: AMD EPYC 7502P (Zen 2). Every run used 2 threads (`--threads 2`) pinned with `taskset -c 0-7 nice -n 10` to cores shared with other jobs, so wall times are noisy; the CPU (user) time is the stable figure. Build: `g++ -O3 -march=native -std=c++17 -pthread`, default options. Logs: `logs/`.

## Thresholds k = 13, 14, 15 (2 threads)

| k | N | answer | nodes | wall | CPU (user) | pieces (split) |
|---:|---:|---|---:|---:|---:|---|
| 13 | 592 = M(13) + 1 | no cover | 383,556 | 3.5 s | 6.9 s | 6,991 (7) |
| 14 | 803 = M(14) + 1 | no cover | 3,149,744 | 42.3 s | 84.4 s | 6,916 (7) |
| 15 | 959 = M(15) + 1 | no cover | 59,097,809 | 812.5 s | 1,494.1 s | 79,901 (8) |
| 13 | 591 = M(13) | cover found | | 3.1 s | 2.6 s | (8) |
| 14 | 802 = M(14) | cover found | | 28–46 s | 45.2 s | (8) |
| 15 | 958 = M(15) | cover found | | 190.7 s | 367.9 s | (8) |

The covers found are the published ones for k = 13, 14 and 15 (the search reached the same sets). Growth of the CPU time at M(k) + 1: ×12.2 from 13 to 14, ×17.7 from 14 to 15.

## Estimate for k = 16, N = 1272

**Direct sample (the method used).** With `--split 8` the search has 79,762 pieces. Every 100th piece (`--sample 100 37`, 798 pieces spread evenly over the whole tree) was searched to the end with the final program:

- 798 pieces, 5,853,126 nodes, sum of piece times 231.7 s (216.6 s of CPU for the run, including the shared prefix);
- mean 0.290 s per piece, largest single piece 1.6 s in all samples.

Scaled by 100: about **585 million nodes and 23,000 CPU seconds ≈ 6.4 CPU hours**. Three other systematic samples (1/800 with an earlier build, 1/200 with an earlier build, 1/800 with the final options) gave 0.28–0.30 s per piece, i.e. 22,000–24,000 CPU seconds.

**Cross-check by growth.** 1,494 CPU s at k = 15 times the observed growth factors (12–18) gives 18,000–27,000 CPU seconds, consistent with the sample.

**Expected run.** About 6.5 CPU hours (range 5–8), that is roughly 14–17 minutes of wall time on 28 threads if the cores are free; the pieces are small (≤ 2 s seen), so the end of the run is not held up by a long piece.

## Cost of the controls in `run.sh`

- M(k) for k ≤ 15: about 2,000 CPU s (dominated by k = 15: 1,494 + 368 s).
- Brute force, ablations, follow and planted controls: a few CPU minutes.
- Must-succeed k = 16, N = 1210: instant.
- Must-succeed k = 16, N = 1270 (free search): `--locate` puts the search path of the known cover B ∪ (B + 1) in piece 30,351 of 79,832; in the 1272 sample, pieces before that index take 43 % of the time, so the free search should stop after at most about 2.8 CPU hours (earlier if it meets another cover first). Not run to the end during development (stopped after 171 pieces).
- N = 1271 (optional, `MUST_SUCCEED=1210,1270,1271`): the known cover's path is in piece 40,957 of 79,781, about 54 % of the time, so about 3.4 CPU hours at most.

Total for `THREADS=28 ./run.sh`: about 2,000 s + 2.8 h + 6.4 h ≈ 9.8 CPU hours, about 21 minutes of wall time on 28 free cores.
