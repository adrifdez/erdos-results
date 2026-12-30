# Specification: M(16) for Erdős problem 32

## The quantity

For k ≥ 1, M(k) is the largest N ≥ 2 such that some set A of at most k non-negative integers ("shifts") satisfies [2, N] ⊆ P + A, where P is the set of primes: every integer n with 2 ≤ n ≤ N can be written n = p + a with p prime and a ∈ A. This is the finite question behind Formal Conjectures `FormalConjectures/ErdosProblems/32.lean` (`IsAdditiveComplementToPrimes`), in the form used by the published table below.

## What is published

- M(1 … 15) = 3, 8, 14, 26, 39, 94, 118, 149, 179, 302, 395, 534, 591, 802, 958, with witnesses: Txena, https://erdosproblemaday.com/submission/xjtd39 (VERIFIED), repository https://github.com/iamtxena/erdos-32-partial (README and SUBMISSION_DRAFT.md give the witnesses and the proofs of a parity lemma and a mod-6 pruning lemma). M(15) < 959 rests there on a single C++ program.
- M(16) ≥ 1271: the set {0, 1, 5, 7, 8, 14, 16, 17, 21, 25, 45, 60, 144, 206, 208, 279} covers [2, 1271] (found by the erdosproblemaday.com reviewer of submission gy6sas). M(16) ≥ 1270 by B ∪ (B + 1) with B = {0, 4, 6, 16, 20, 24, 44, 278} (Beltran, gy6sas). No upper bound for M(16) is published; the gy6sas team wrote that the search for 1271 had not been done.

You may read README files, prose documents (such as SUBMISSION_DRAFT.md) and data files of these repositories. Do not read or run code written by other people.

## Target

Decide whether some set of 16 shifts covers [2, 1272].
- If none does, M(16) = 1271 (with the witness above). This is the main goal.
- If one does, output it; then continue upward to find M(16).

## Requirements

- One program, in C or C++ (Python allowed for drivers, checkers and controls), with a `run.sh` that builds it, runs the controls, and then runs the target; it takes the number of threads from `THREADS` (default 8), splits the work into independent pieces that are recorded as they finish, and can be stopped and resumed without losing finished pieces.
- Exactness: integer arithmetic only, an exact prime sieve, and a complete search. Every pruning rule must be stated and proved in the README (you may use the parity and mod-6 lemmas from Txena's SUBMISSION_DRAFT.md, but re-prove them in your README in your own words, and test them).
- Output for the target: either a covering set (checked by the checker below) or a statement that none exists, with the number of nodes or leaves visited per piece and the time.
- A separate checker (`check_witness.py`, plain Python, exact) that reads a set of shifts and N and verifies [2, N] ⊆ P + A from the definition.
- Controls, each with an expected result, run by `run.sh` before the target:
  - brute force from the definition (all sets of k shifts with shifts bounded by N − 2) for k ≤ 4 or as far as it is fast, compared with the main program;
  - the main program must reproduce M(k) for every k ≤ 15 that it can afford (at least k ≤ 13; k = 14 and 15 if feasible, with their times): for each, find a cover of [2, M(k)] and prove that none covers [2, M(k) + 1];
  - must-succeed controls: with k = 16 it must find a cover for N = 1210 and N = 1270 (and N = 1271 if it can, which is a strong test of completeness), and a planted case: pick a random set of k shifts, compute the largest N it covers, and check the program finds a cover there;
  - must-fail controls: a witness with one shift changed or removed must be rejected by the checker; a deliberately broken pruning rule (behind a flag) must make some control disagree.
- Measure first: time for k = 13, 14 and 15 at N = M(k) + 1 with 2 threads; extrapolate to k = 16 at N = 1272 and write the estimate (CPU hours, with how it was obtained) in `MEASURE.md`.
- README.md: the method, the completeness argument, every lemma used with its proof, how to run, the measured times.

## Rules

- Do not read the other program's folder (local or remote).
- No code comments.
