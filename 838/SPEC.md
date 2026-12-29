# Specification: minimum number of convex subsets of 15 points (Erdős problem 838)

## Quantity

For a finite set P of points in the plane with no three collinear, let conv(P) be the number of subsets of P in convex position, counting the empty set, the singletons and the pairs (so a set of n points always has at least 1 + n + C(n,2) + C(n,3) of them). f(n) is the minimum of conv(P) over all n-point sets with no three collinear. Known: f(10) = 245, f(11) = 350, f(12) = 487, f(13) = 662, f(14) = 886 (published), and 1157 ≤ f(15) ≤ 1171 (published 27 December 2026).

The task: an exhaustive search that decides, for a given threshold T, whether some 15-point set can have conv(P) ≤ T, by enumerating abstract order types.

## Abstract order types

Label the points 1..n. The orientation χ(i,j,k) ∈ {+1, −1} of an ordered triple says whether i, j, k turn counterclockwise. A labelled abstract order type on n points is a map χ on ordered triples, alternating under permutations, that is a uniform acyclic chirotope of rank 3:
- the three-term Grassmann–Plücker relations hold on every 5-subset (for uniform rank 3, this is equivalent to the chirotope axioms);
- every 4-subset is acyclic: as for real points, its four points are either in convex position or one of them lies inside the triangle of the other three (in oriented-matroid terms, the circuit of the four vectors (x, y, 1) is not all-positive).
Every set of points in general position gives one; not every abstract order type is realizable.

Two labelled types are isomorphic if one becomes the other by relabelling the points and possibly reflecting (χ → −χ). Counts below are of isomorphism classes.

A subset S is in convex position if no point of S lies inside a triangle of three other points of S (for abstract types: for no 4 points a, b, c, d of S does d lie inside abc, read from the signs). Let c_k(M) be the number of k-subsets in convex position of a type M. Then conv(M) = Σ_k c_k(M).

Known unrestricted counts of abstract order types (isomorphism classes up to relabelling and reflection) for n = 3, 4, …, 9: 1, 2, 3, 16, 135, 3315, 158830.

## The deletion-chain lemma (prove it yourself in your README)

Fix the target size N (15 for the main run) and a threshold T, and put X = T − (1 + N + C(N,2) + C(N,3)). For a type M on m ≤ N points define

    W_m(M) = Σ_{k=4..8} C(N,k) / C(m,k) · c_k(M).

Claim: if P has N points and conv(P) ≤ T, then there is a chain P = M_N ⊃ M_{N−1} ⊃ … ⊃ M_3, each obtained from the previous one by deleting one point, with W_m(M_m) ≤ X for every m. (Hint: average W_{m−1} over the m one-point deletions of M_m.)

So the search can grow types from 3 points upward, keeping at each size m only the types with W_m ≤ X, extending each kept type by one point in all possible ways, and at size N keeping the types with conv ≤ T. If nothing survives at size N, then f(N) > T.

## What the program must do

Write your own program (C or C++ for the search; Python allowed for tooling). It must:
1. enumerate, for given N and T, at each size m = 3 … N the isomorphism classes of abstract order types that extend a kept type of size m − 1 by one point and satisfy W_m ≤ X (at size N: conv ≤ T), deduplicated up to relabelling and reflection;
2. prove in the README that the extension step generates every one-point extension that is an abstract order type (no type is missed), and that the deduplication is correct;
3. print a table with one line per size m: the number of kept classes, and at sizes N − 1 and N a histogram of conv;
4. write the kept classes of sizes N − 1 and N to files, one per line, as a 0/1 string of length C(m,3) giving the orientation of each triple i < j < k in lexicographic order (1 for counterclockwise), under any labelling of your choice;
5. run with N, T and a thread count from the command line, and be resumable or fast enough not to need it.

Also write:
- an independent recount script that, given point coordinates (integers), counts the convex subsets exactly by a different method from the search's;
- a script that converts the lists of item 4 to a canonical form you define (minimum over relabellings and reflection, or another proven canonical form), so that two programs' lists can be compared as sets.

## Controls (all must pass)

- Without a threshold (keep everything), the counts for n = 4 … 9 must be 2, 3, 16, 135, 3315, 158830 (9 may be slow; do at least up to 8).
- N = 10: T = 244 must leave nothing at size 10; T = 245 must leave something (f(10) = 245).
- N = 11: T = 349 nothing, T = 350 something (f(11) = 350).
- N = 14 with T = 886: report the histogram at size 14 (the published work found abstract types with 884, 885 and 886 convex subsets, of which only some 886 ones are realizable; your histogram's minimum entries should match 884: 1, 885: 3, 886: 13).
- N = 12 with T = 486: report what survives at size 12 (the published work found 6 abstract, non-realizable types with 486).
- Controls that must fail: a deliberately broken weight, a threshold off by one, and a broken extension step (e.g. dropping some extensions) must each change some control above.
- The recount script must agree with the search's own count on at least 20 random integer point sets of 8 to 15 points, and reject a set with three collinear points.

## Main runs

N = 15 with T = 1156, T = 1166 and T = 1167. For T = 1156 also report the kept counts per size (a published table exists for this threshold in github.com/iamtxena/erdos-838-partial: you may read its README and data files to compare counts, but do not read or run its code).

## Machine and rules

- Heavy work only on the shared compute server (no sudo). Installed: gcc, g++, python3 (with gmpy2), nauty, pari-gp. Work only in your own folder there.
- Prefix every heavy command with `taskset -c 0-7 nice -n 10`. Another job is using these cores now: use at most 4 threads until told otherwise, and keep RAM under 20 GB.
- Do not read anything in this problem's project folder except this SPEC, and nothing in other job folders on the compute server. Do not read or run code by other people for this problem.
- Measure on small cases before the main runs; the main runs together should fit in about 2 hours on 4 threads. If they will not, stop and report the measured estimate.
- No code comments. Write the README in English.
