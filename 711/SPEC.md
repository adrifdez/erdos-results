# Specification: M(29) and M(30) for Erdős problem 711

## The quantity

For n ≥ 1 and m ≥ 0, f(n, m) is the least L such that the open interval (m, m + L) contains distinct integers a_1, …, a_n with k | a_k for every 1 ≤ k ≤ n (Formal Conjectures, `FormalConjectures/ErdosProblems/711.lean`, `HasDivisibleDistinctTuple`: a injective, m < a_i < m + L, (i+1) | a_i, all natural numbers). M(n) = max over m of f(n, m).

Window form. For integers a and t ≥ 1 let W_t(a) = {a, a+1, …, a+t−1}. W_t(a) is *good* (for n) if there are distinct x_1, …, x_n ∈ W_t(a) with k | x_k, and *deficient* otherwise (no system of distinct representatives of the sets W_t(a) ∩ kℤ, k = 1…n). The interval (m, m+L) holds exactly W_{L−1}(m+1), so f(n, m) = 1 + min{t : W_t(m+1) good}, and

- M(n) ≥ t + 2 if some window W_t(a) is deficient;
- M(n) ≤ t + 1 if no window W_t(a) is deficient.

Goodness of W_t(a) depends only on a mod Λ(n), where Λ(n) = lcm(1, …, n), so a full sweep of a over [0, Λ(n)) decides every window of length t. Λ(27) = Λ(28) = 80 313 433 200 and Λ(29) = Λ(30) = 2 329 089 562 800. (Starts a with a ≤ 0 do not occur for m ≥ 0, but a ≡ a + Λ(n) makes the sweep over [0, Λ) equivalent to all a ≥ 1.) Any further reduction you use (for example the reflection W_t(a) deficient ⇔ W_t(1 − t − a) deficient, which halves the sweep) must be proved in your README and tested.

## What is published

M(1 … 28) = 2 (n = 1), then 2n − 1 for 2 ≤ n ≤ 12, then 25, 27, 29, 31, 34, 35, 40, 43, 43, 49, 52, 52, 58, 61, 64, 67 for n = 13 … 28. M(27) = 64 and M(28) = 67 come from a full-period sweep. For n = 29 and n = 30 only M ≥ 70 is known: f(29, 21 348 171 602) = 70, and f(29, 3 298 729) ≥ 70, f(30, 3 298 729) ≥ 70 (Hall obstacle S = {23, 24, 25, 26, 27, 29}, whose multiples in the interval fall in only 5 positions). Nobody has published M(29) or M(30).

Number of deficient windows W_t(a), a ∈ [0, Λ(n)), at t = M(n) − 2 (and 0 at t = M(n) − 1 in every case):

| n | 13 | 14 | 15 | 16 | 17 | 18 | 19 | 20 | 21 | 22 | 23 | 24 | 25 | 26 | 27 | 28 |
|---|---|---|---|---|---|---|---|---|---|---|---|---|---|---|---|---|
| t = M − 2 | 23 | 25 | 27 | 29 | 32 | 33 | 38 | 41 | 41 | 47 | 50 | 50 | 56 | 59 | 62 | 65 |
| deficient | 2312 | 2000 | 1716 | 3021 | 32 | 40 252 | 264 | 286 | 286 | 624 | 1664 | 11 596 | 2652 | 19 380 | 1292 | 41 344 |

Finer controls: for n = 27, t = 62, the first deficient start is a = 4 686 508 and the last a = 80 308 746 631; all 1292 have the Hall obstacle {21, …, 27}; split into 8 equal ranges of 10 039 179 150 starts, the counts are 161, 162, 162, 161, 161, 162, 162, 161. For n = 28, t = 65: 29 716 deficient windows have the obstacle {22, 24, 25, 26, 27, 28} and 11 628 the obstacle {22, 23, 24, 25, 26, 28}; in the same 8 ranges, 5168 each. W_62(37 550 594 908) is deficient for n = 27 and W_65(421 829) for n = 28.

Do not read or run anyone else's code, and do not read `problems/711/notes/`. You may read this file and `problems/711/novelty_pre.md`.

## Target

For n = 29 and n = 30: count the deficient windows at t = 68 (expected > 0), then at t = 69, 70, … until a length with no deficient window. Then M(n) = (largest deficient t) + 2. Report every deficient window at the largest deficient t (its start a, and a Hall obstacle: a set S of moduli whose multiples in the window occupy fewer than |S| positions).

## Requirements

- One program in C or C++ (Python allowed for drivers, checkers and controls), with `run.sh` that builds it, runs the controls, then runs the target. It reads the number of threads from `THREADS` (default 8), splits each sweep into independent pieces of fixed, documented ranges of a, records each finished piece (range, count of deficient windows, time) as it finishes, and can be stopped and resumed without losing finished pieces.
- Exactness: integer arithmetic only; every window either decided good by an explicit system of distinct representatives found by the program, or decided deficient by an exact method. Any fast filter must be one-sided and proved.
- A separate checker, `check_witness.py` (plain Python, exact, from the definition), that for given n, t, a confirms that W_t(a) is deficient by verifying a Hall obstacle, and, given a system of representatives, that a window is good. It must also brute-force small n (for example n ≤ 12 over a full period) and agree with the main program.
- Controls, each with an expected result, run before the target:
  - small n by brute force: M(n) for n ≤ 12 and the counts for n = 13 … 16 from the table above;
  - the full table above for n = 17 … 28 (count at t = M − 2, and 0 at t = M − 1), at least n = 27 and 28 with the 8-range counts and obstacle split; give the times;
  - must-succeed: the published deficient windows above are found and confirmed by the checker; f(29, 21 348 171 602) = 70, i.e. W_68(21 348 171 603) deficient and W_69(21 348 171 603) good, for n = 29;
  - must-fail: a deliberately broken decision rule (behind a flag) must change some control count; the checker must reject a non-obstacle and a non-system.
- Measure first: time n = 27 and 28 at one length with 2 threads; extrapolate to n = 29 and 30 (Λ is 29 times larger); write the estimate (CPU hours, how obtained) in `MEASURE.md`.
- README.md: the method, the completeness argument, every lemma with its proof, how to run, measured times.

## Rules

- Do not read the other program's folder (local or remote).
- No code comments.
