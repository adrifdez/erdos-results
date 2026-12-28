# Referee report: f(41..48) = 19, 19, 20, 20, 20, 21, 21, 21

**Outcome.** I could not refute any of the eight values. I found no unsound cut in either search program. Both programs, rerun here, give the lower bounds, and an independent checker confirms the upper bounds. The defects found are in `check.py` and in what the package omits. None of them changes a claimed value.

## 1. Reduction

Checked by hand.

- **Ranges.** C ⊂ {n+1..2n−1} minus n gives {1..N} with N = n−1. B ⊂ {2n+1..4n−1} minus 2n gives {1..2N+1}. Sums of two distinct elements of {1..N} fill {3..2N−1}, so the useless elements of B are exactly 2n+1, 2n+2, 4n−2 and 4n−1. Removing them only lowers |B|.
- **Distinctness.** An element t = 2i does not forbid i alone. Both programs, `check.py` and `verify.py` exclude the diagonal.
- **min–max.** "Largest t such that every B has a C with |B|+|C| ≥ t" is min over B of (|B| + max|C|). Using α ≤ s instead of α = s does not change the minimum over s.
- **s ≥ N** gives s + K ≥ N, attained at s = N, K = 0. **s = 1** gives K = 2N−3, because every sum in {3..2N−1} is the sum of some pair. **1 ≤ s < N** gives K ≥ 1.
- **Windows.** The interval {i..j} uses sums 2i+1..2j−1, and translation by i−1 maps them to 3..2L−1. Correct. Windows {1..i} and {i..j} use disjoint sums, which `descending.cpp` needs.
- **Reflection.** t → 2N+2−t preserves {3..2N−1}, |T| and α. One of T and its mirror image has low ≤ high, so 2·low + centre ≤ |T| ≤ budget. The other cuts hold for every valid T, including the mirror image, so combining them loses nothing. `windows.cpp` bounds the low side and `descending.cpp` the high side. Each is a legitimate choice on its own.

## 2. Code

### windows.cpp, no unsound cut found

- `hasIndependentSet`: taking a vertex of degree ≤ 1 is safe. The shortcut `available >= 3*wanted` is reached only when all degrees are 2, that is, on disjoint cycles, where α ≥ available/3. Otherwise it branches on a vertex in or out.
- `admissible` at vertex v looks only for independent sets that contain v. All sums used are ≤ 2v−1 and already decided.
- `violatesWindow` and `violatesPrefix` only use lengths < N, already proved. In `violatesPrefix` the undecided sum 2v counts as absent, which weakens the cut and is safe.
- Shifts: the largest is 125 on 128 bits and 62 on 64 bits, for N ≤ 62.

### descending.cpp, no unsound cut found

- `outstanding_[next][last]` is a valid lower bound for |T ∩ [3, 2·last−1]|. `need_[vertices]` is still 0 when an instance is built, so no unproved length is used.
- The window test at odd `decided` reads only decided sums.
- The pattern cache stores real independent sets by relative position and checks that they fit, so a hit is always a true independent set.
- `grow` branches on a vertex and its neighbours (a maximal independent set meets the closed neighbourhood). The greedy matching bound is an upper bound for α.
- Largest shift 124 on 128 bits.

### Direct test that no solution is cut

`completeness.cpp` includes the bodies of both programs unchanged. My own search, without windows or reflection, produces every T of size K(N,s), and at budget K+1 every T where that search stops. Each suitably oriented T is passed through every level of `admissible` and `survives`. 308,931 (T, budget) cases, s = 1..8, N up to 20–25: none lost. With deliberately tightened cuts the same test does report losses (for example 89 at s=5, N=11), so it can detect the fault.

### check.py

- Every clause follows from the hypotheses: counter definitions, |T| ≤ k, low ≤ ⌊k/2⌋, windows of proved shorter lengths, and one clause per (s+1)-set. Replacing amounts above k+1 by "false" is valid because |T| ≤ k.
- 386 formulas with all (s+1)-sets, every N ≤ 9, every s, budgets 0..K+1, with and without windows: UNSAT exactly when k < K(N,s).
- With no step list, a false step was rejected (exit code 1). With a step list, false steps can be accepted. See defect 1.

## 3. Own computation from the original statement

`brute.cpp` works with B ⊂ {2n+1..4n−1} and C ⊂ {n+1..2n−1}. It marks the sum set of every C and takes maxima over subsets for all 2^(2n−1) sets B. No graph, window, reflection or reduction.

| n | 2 | 3 | 4 | 5 | 6 | 7 | 8 | 9 | 10 | 11 | 12 | 13 | 14 | 15 | 16 | 17 |
|---|---|---|---|---|---|---|---|---|---|---|---|---|---|---|---|---|
| f(n) | 1 | 2 | 3 | 3 | 4 | 4 | 5 | 5 | 6 | 6 | 7 | 7 | 8 | 8 | 9 | 9 |

- K(N,s) agrees with both programs in all 120 cells with 1 ≤ s < N ≤ 16, including large s where one to three sums are enough.
- f(3)..f(17) obtained through the reduction agree with the table.
- `hitting.cpp` (branch on the sums of an uncovered set; no windows, no reflection) agrees with both programs in 127 cells, s = 1..8, N up to 26.
- Differences found: none.

## 4. Which runs give f(48) ≥ 21

N = 47. The bound needs K(47,s) ≥ 21−s for every s.

- s ≥ 21: trivial. s = 20: K ≥ 1 because 20 < 47. s = 1: K = 91.
- **s = 2, …, 19: eighteen runs, `windows s 47 20` or `descending s 47 20 <threads>`.** Each must end with `EXCEEDS s=<s> N=<v> K>=<21−s>` with v ≤ 47. Monotonicity in N then gives K(47,s) ≥ 21−s.
- A run ending in `REACHED s=<s> N=47 K=<k>` has s + k ≤ 20 and would refute the claim. A run without a final `EXCEEDS` line proves nothing. A value limit of 19 is not enough. A larger N argument is fine only if v ≤ 47.

I reran them. The final lines are:

| s | 2 | 3 | 4 | 5 | 6 | 7 | 8 | 9 | 10 | 11 | 12 | 13 | 14 | 15 | 16 | 17 | 18 | 19 |
|---|---|---|---|---|---|---|---|---|---|---|---|---|---|---|---|---|---|---|
| v | 21 | 22 | 27 | 30 | 34 | 34 | 39 | 40 | 42 | 42 | 44 | 44 | 45 | 44 | 43 | 39 | 37 | 39 |
| K ≥ | 19 | 18 | 17 | 16 | 15 | 14 | 13 | 12 | 11 | 10 | 9 | 8 | 7 | 6 | 5 | 4 | 3 | 2 |

- `windows.cpp`: all eighteen runs completed.
- `descending.cpp`: s = 2..6 and 13..19 completed directly. s = 12 was resumed from its own log. For s = 7..11 the remaining UNSAT steps were run in slices of the first search layer (`slices.log`), with window values taken from the `windows.cpp` logs, so those five are not a fully separate chain. All slices were UNSAT.
- Where both programs report K(N,s) they agree. Every SAT set in the logs was checked with my own independence routine.
- The same logs give lower bounds 19, 19, 20, 20, 20, 21, 21, 21 for n = 41..48, and 15, 15, 16, 16, 16, 17, 17, 17, 18, 18, 18 for n = 30..40. All equal the claimed values.

## 5. Witnesses

`table.py` recomputes max|C| from the original statement with a different algorithm. All 22 witnesses (n = 30..51) have distinct elements in range and the stated total, and `largest_C` is right. No witness contradicts a window bound. For n = 49, 50, 51 the package gives only the upper bound 22. I did not compute lower bounds there.

## Defects by severity

1. **Medium, `check.py`: a partial run reports unchecked steps as proved.** `proven[vertices] = budget + 1` is executed for steps that were not requested or that failed. Input: s = 3, files `N4_k0, N4_k1, N7_k2, N7_k3` with all 4-subsets, call `check.py <root> 3 <tools> 0 2 3`. It marks step k=3 at N=7 VERIFIED, prints `"proved": [[4, 2], [7, 4]], "failures": 0` and exits 0. The truth is K(4,3) = 1 and K(7,3) = 3. A run without a step list rejects the bad step and exits 1. Only complete runs, or partial runs that together cover every step of the same files, may be cited.
2. **Medium, package: the lower bound cannot be checked from the files given.** The dossier names no runs, and there are no logs and no `.sets` files. Section 4 lists what is needed.
3. **Low, `check.py`: success without the needed conclusion.** It never compares the last bound with a target. With a missing or empty folder it prints `"proved": [], "failures": 0` and exits 0.
4. **Low, `check.py`: two files with the same k and different N.** Only one is kept, without a warning. Found by reading, not run. This cannot create a false bound.
5. **Low, both programs: N is silently capped at 62.** Found by reading. Irrelevant for N = 47.
6. **Cosmetic, `verify.py`: the field `largest_C` is never compared.**

Unsound pruning, off-by-one errors, shift overflow, use of unproved bounds: none found.

## Not checked

- The certificates themselves: no `.sets` files were supplied. I did not have `drat-trim`, so the `check.py` tests used my own small RUP checker in its place.
- Novelty, the wording on the problem's page and the contents of A401830 (no network use).
- Values of K(N,s) for 17 ≤ N ≤ 47 outside the 127 cells above rest on the two given programs. My own searches do not reach them.
- Sizes near N = 62: `windows.cpp` finished for the nine values of s tried. `descending.cpp` agreed for s = 31, 32, 45, 60, 61 and hit my 40 s limit for s = 27..30.
- A process listing showed someone else's job running `descending` with arguments `48 21`. I did not open its files or output.

## Files

Sources and logs are in this folder. `windows_body.inc` and `descending_body.inc`, needed to compile three of them, are the given programs without their `#include` lines.
