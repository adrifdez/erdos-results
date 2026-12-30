# Specification: exact μ(N) for Erdős problem 1200

## The quantity

For an integer N ≥ 2, μ(N) is the minimum of Σ_{p∈P} 1/p over all sets P of primes p ≤ N for which there exist residues a_p (mod p), one for each p ∈ P, such that every integer n with 1 ≤ n ≤ N satisfies n ≡ a_p (mod p) for at least one p ∈ P. Such a pair (P, (a_p)) is a covering of [1, N].

This is the finite version of Formal Conjectures `FormalConjectures/ErdosProblems/1200.lean` (`erdos_1200`) with x = N + 1: primes p < x and integers 1 ≤ n < x. It is the convention of the published tables below.

## Target

1. μ(N) for 101 ≤ N ≤ 112, exactly, as a fraction and as a decimal with 12 digits, with an optimal P and its residues. If the run is fast enough, continue to N = 126; report how far the run got.
2. As a control, the same program must reproduce the published μ(N) for every N ≤ 100.

## What is published

- N ≤ 40: erdosproblemaday.com report for problem 1200.
- N ≤ 64: F. Moreno Ruiz, https://erdosproblemaday.com/submission/e7upng.
- 65 ≤ N ≤ 94: backlands420 (submissions gp9g4n and 4z74hm, repositories under github.com/backlands420).
- 79 ≤ N ≤ 100: N. F. Martini, https://erdosproblemaday.com/submission/y2tkaf, repository https://github.com/rolottr/erdos-1200-mu-exact-79-100. Example: μ(100) = 1.243993671637, attained by all primes ≤ 100 except 2 and 17.
- Upper bounds only: I. Ameztoy, μ(N) < 13/10 for 101 ≤ N ≤ 1000 (submission tacu2w); D. Balsa, 79 ≤ N ≤ 90 (9weexh).

You may read the README files and data files of these repositories to get the published values. Do not read or run code written by other people.

## Facts you may use (prove each one you use in your README)

- Monotonicity in P: if P admits a covering of [1, N], so does every set of primes ≤ N that contains P.
- Hence, given an upper bound U ≥ μ(N), μ(N) is the least value Σ_{p∈P} 1/p among sets P with Σ 1/p ≤ U that admit a covering, and to show that no set with Σ 1/p < S covers it suffices to check the sets that are maximal under inclusion among those with Σ 1/p < S.
- Monotonicity in N: a covering of [1, N + 1] restricts to a covering of [1, N]; so if N + 1 is not prime, μ(N + 1) ≥ μ(N).
- Comparisons of sums Σ 1/p must be exact. Floating point may be used to prune only with a margin proved safe in the README, and every decision at a tie or near a tie must be made exactly (rationals, GMP, or integer numerators over the product of the primes involved; note that the product of the primes ≤ 113 exceeds 2^128).

## Requirements

- One program, in C or C++ (Python allowed for drivers, checkers and controls), with a `run.sh` that builds it, runs the controls and then the target range, writes one record per N, can be stopped and resumed without losing finished N, and takes the number of threads from an environment variable `THREADS` (default 8).
- Exactness: the decision "P admits a covering of [1, N]" must come from a complete search, not a heuristic. Explain in the README why the search is complete and why every set that needs checking is checked.
- For every N, output: μ(N) as an exact fraction and as a decimal; one optimal P with its residues; the upper bound U used and where it came from; the number of sets checked; the time.
- A separate checker (`check_witness.py`, plain Python, exact arithmetic) that reads a covering and verifies it covers [1, N] and computes its sum exactly.
- Controls, each with an expected result, in `controls.py` or `controls.sh`, all run by `run.sh` before the target:
  - brute force over every set of primes and every choice of residues for N ≤ 20 (or as far as it is fast), compared with the main program for each N;
  - every published μ(N) for N ≤ 100, compared to at least 10 significant digits, and the published optimal sets where they are given;
  - controls that must fail: a witness with one residue changed so that some n is left uncovered; a witness with one prime removed; the main program run with an upper bound U below μ(N) must report that nothing with Σ 1/p ≤ U covers.
- Time: measure N = 100 first and report the time per set checked. The whole target range should be repeatable in under about 20 minutes with 8 threads if possible, because the website may re-run it; if not, say how long it takes.
- README.md: the method, the completeness argument, every lemma used with its proof, how to run, and the measured times.

## Rules

- Do not read the other program's folder.
- No code comments.
