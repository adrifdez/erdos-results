# Claim to check: 1501 ≤ f(16) ≤ 1530 (Erdős problem 838)

## Quantity

For a finite set P of points in the plane with no three collinear, conv(P) is the number of subsets of P in convex position, counting the empty set, the singletons and the pairs. A set of n points always has at least 1 + n + C(n,2) + C(n,3) of them (697 for n = 16). f(n) is the minimum of conv(P) over all n-point sets with no three collinear. This is the convention of Formal Conjectures (`FormalConjectures/ErdosProblems/838.lean`, `numConvexSubsets`).

Published values: f(10) = 245, f(11) = 350, f(12) = 487, f(13) = 662, f(14) = 886 (github.com/NikolSavova/erdos-838-convex-subsets and github.com/rohanarun/erdos-838-convex-polygon-minima), 1157 ≤ f(15) ≤ 1171 (github.com/iamtxena/erdos-838-partial), and a recent unverified claim f(15) = 1167. Nothing published for 16 points.

## The claim

1. Upper bound: the 16 integer points in `claims/witness16_1530.txt` (one point "x y" per line) have no three collinear and conv = 1530 (by size: 1, 16, 120, 560, 653, 161, 18, 1).
2. Lower bound: every 16-point set in the plane with no three collinear has conv ≥ 1501. Stronger: no uniform acyclic rank-3 chirotope (abstract order type) on 16 elements has conv ≤ 1500, where convex position is read from the signs (a subset is in convex position if no element of it lies inside a triangle of three others of it).

## How the lower bound was obtained

An exhaustive search over abstract order types, grown one point at a time with this pruning lemma.

Fix N = 16 and T = 1500, and put X = T − (1 + N + C(N,2) + C(N,3)) = 803. For a type M on m < N points let c_k(M) be the number of its k-subsets in convex position and

    W_m(M) = Σ_{k=4..min(8,m)} C(N,k) / C(m,k) · c_k(M).

Lemma: if P has N points and conv(P) ≤ T, then there is a chain P = M_N ⊃ M_{N−1} ⊃ … ⊃ M_3, each obtained from the previous one by deleting one point, with W_m(M_m) ≤ X for every m < N (and conv(M_N) ≤ T). Sketch: Σ_{k≥4} c_k(P) ≤ X, so W_{N−1} averaged over the N one-point deletions of P is at most Σ_{k=4..8} c_k(P) ≤ X; and the average of W_{m−1} over the m one-point deletions of M_m equals W_m(M_m), so some deletion keeps W ≤ X.

The search keeps, at each size m, the isomorphism classes (relabelling and reflection) of abstract order types with W_m ≤ X that arise as one-point extensions of kept classes of size m − 1, and at size 16 the ones with conv ≤ 1500. Claimed number of kept classes per size for N = 16, T = 1500 (two separately written programs give the same table):

| m | 3 | 4 | 5 | 6 | 7 | 8 | 9 | 10 | 11 | 12 | 13 | 14 | 15 | 16 |
|---|---|---|---|---|---|---|---|---|---|---|---|---|---|---|
| kept | 1 | 1 | 1 | 5 | 31 | 262 | 3268 | 43185 | 454029 | 2374151 | 3140866 | 253789 | 26 | 0 |

The kept classes of size 14 are in `claims/kept14_T1500.txt.xz` (253 789 lines) and those of size 15 in `claims/kept15_T1500.txt` (26 lines). Each line is a 0/1 string of length C(m,3) giving the orientation of each triple a < b < c (labels 0..m−1, triples in lexicographic order), 1 meaning one orientation and 0 the other. Reflection does not change convexity, so the sign convention does not matter for conv. Each class is given by one representative (a canonical labelling of the program); any relabelling is the same class.

## What to try

You are asked to refute this claim, or to say that you could not. Ideas, in no particular order; do what you judge most useful in the time available:

- Recount the witness exactly by your own method (integer arithmetic), and check that no three points are collinear.
- Check the proof of the lemma, including the truncation at k = 8, the different rule at size N, and the role of the empty set, singletons, pairs and triples.
- Look for a 16-point set (real or abstract) with conv ≤ 1500 by any heuristic: local search from the witness, adding a point to good 15-point sets, random search. Any such set refutes the claim.
- Check the last steps from the lists: every listed class should be a valid acyclic chirotope with W ≤ 803; extend every listed 14-point class by one point in all possible ways and check that the 15-point extensions with W_15 ≤ 803 are, up to isomorphism, exactly the 26 listed; extend the 26 and check that no 16-point abstract order type with conv ≤ 1500 appears.
- Write your own chain search (or another method) and compare the kept counts per size with the table above, for all sizes if you can afford it, or at least for the small sizes, and for smaller N and T against the published values of f(10..14).

## Rules for this review

- Work only in your own folder on the shared compute server. Prefix heavy commands with `taskset -c 0-7 nice -n 10`, use at most 6 threads, and keep RAM under 30 GB. Free disk on that machine is limited: keep your folder under 5 GB. Installed: gcc, g++, python3 with gmpy2, nauty (`nauty-geng`), pari-gp.
- Do not read other folders on the compute server, and on the local machine read only this file and `claims/`.
- You may read the README and data files of the published repositories above, but do not read or run code written by other people for this problem.
- Budget: about 3 hours of wall time. If something would take longer, measure it on a small case and report the estimate instead.
- Write your report to `REPORT.md` next to this file with the checks you ran, their outputs, and a final line `VERDICT: REFUTED` (with the counterexample or the error) or `VERDICT: NO REFUTATION FOUND`. Copy your code next to it.
