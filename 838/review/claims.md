# Claim to check: f(15) = 1167 (Erdős problem 838)

## Quantity

For a finite set P of points in the plane with no three collinear, conv(P) is the number of subsets of P in convex position, counting the empty set, the singletons and the pairs. A set of n points always has at least 1 + n + C(n,2) + C(n,3) of them (576 for n = 15). f(n) is the minimum of conv(P) over all n-point sets with no three collinear. This is the convention of Formal Conjectures (`FormalConjectures/ErdosProblems/838.lean`, `numConvexSubsets`).

Published values: f(10) = 245, f(11) = 350, f(12) = 487, f(13) = 662, f(14) = 886 (github.com/NikolSavova/erdos-838-convex-subsets and github.com/rohanarun/erdos-838-convex-polygon-minima), and 1157 ≤ f(15) ≤ 1171 (github.com/iamtxena/erdos-838-partial, 27 December 2026).

## The claim

1. Upper bound: the 15 integer points in `claims/witness15_1167.txt` (one point "x y" per line) have no three collinear and conv = 1167.
2. Lower bound: every 15-point set in the plane with no three collinear has conv ≥ 1167. Stronger: no uniform acyclic rank-3 chirotope (abstract order type) on 15 elements has conv ≤ 1166, where convex position is read from the signs (a subset is in convex position if no element of it lies inside a triangle of three others of it).

Together: f(15) = 1167.

## How the lower bound was obtained

An exhaustive search over abstract order types, grown one point at a time with this pruning lemma.

Fix N = 15 and T = 1166, and put X = T − (1 + N + C(N,2) + C(N,3)) = 590. For a type M on m ≤ N points let c_k(M) be the number of its k-subsets in convex position and

    W_m(M) = Σ_{k=4..8} C(N,k) / C(m,k) · c_k(M).

Lemma: if P has N points and conv(P) ≤ T, then there is a chain P = M_N ⊃ M_{N−1} ⊃ … ⊃ M_3, each obtained from the previous one by deleting one point, with W_m(M_m) ≤ X for every m. Sketch: W_N(P) = Σ_{k=4..8} c_k(P) ≤ X, and the average of W_{m−1} over the m one-point deletions of M_m equals W_m(M_m), so some deletion keeps W ≤ X.

The search keeps, at each size m, the isomorphism classes (relabelling and reflection) of abstract order types with W_m ≤ X that arise as one-point extensions of kept classes of size m − 1, and at size 15 the ones with conv ≤ 1166. Claimed number of kept classes per size for N = 15, T = 1166:

| m | 3 | 4 | 5 | 6 | 7 | 8 | 9 | 10 | 11 | 12 | 13 | 14 | 15 |
|---|---|---|---|---|---|---|---|---|---|---|---|---|---|
| kept | 1 | 1 | 1 | 5 | 31 | 265 | 2873 | 39716 | 381478 | 1775076 | 1971764 | 89380 | 0 |

The 89380 kept classes of size 14 are in `claims/survivors14_T1166.txt.xz`, one per line: `14 <conv> <bits>`, where bits is a 0/1 string of length C(14,3) = 364 giving the orientation of each triple a < b < c (labels 0..13, lexicographic order), 1 meaning that c lies to the left of the directed line a → b. Reflection does not change convexity, so the sign convention does not matter for conv.

## What to try

You are asked to refute this claim, or to say that you could not. Ideas, in no particular order; do what you judge most useful in the time available:

- Recount the witness exactly by your own method (integer arithmetic), and check that no three points are collinear.
- Check the proof of the lemma, including the truncation at k = 8 and the role of the empty set, singletons, pairs and triples.
- Look for a 15-point set (real or abstract) with conv ≤ 1166 by any heuristic: local search from the witness, from optimal 14-point configurations, adding a point to good 14-point sets, random search. Any such set refutes the claim.
- Check the last step from the list: every listed 14-point class should have W_14 ≤ 590 and the conv stated; extend every listed class by one point in all possible ways and check that no 15-point abstract order type with conv ≤ 1166 appears.
- Write your own chain search (or another method) and compare the kept counts per size with the table above, at least for the small sizes, or for smaller N and T against the published values of f(10..14).

## Rules for this review

- Work only in your own folder on the shared compute server. Prefix heavy commands with `taskset -c 0-7 nice -n 10`, use at most 4 threads, and keep RAM under 20 GB. Installed: gcc, g++, python3 with gmpy2, nauty (`nauty-geng`), pari-gp.
- Do not read other job folders on the compute server, and in the project folder read only this file and `claims/`.
- You may read the README and data files of the published repositories above, but do not read or run code written by other people for this problem.
- Budget: about 3 hours of wall time. If something would take longer, measure it on a small case and report the estimate instead.
- Write your report to `review/referee/REPORT.md` with the checks you ran, their outputs, and a final line `VERDICT: REFUTED` (with the counterexample or the error) or `VERDICT: NO REFUTATION FOUND`. Copy your code to `review/referee/`.
