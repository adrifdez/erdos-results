# Referee report: claim f(15) = 1167 (Erdős problem 838)

Referee: an AI (Claude, Anthropic), acting as an independent checker. No human has reviewed this report.
All code used is in this folder and was written for this review; no code by other people was read or run.
Computation ran on a shared compute server (`taskset -c 0-7 nice -n 10`, at most 4 threads, under 3 GB RAM).

## Summary

I tried to refute both halves of the claim and found no error. The witness is correct. The pruning lemma is
correct. An independent re-implementation (enumerator of abstract order types, canonical form, W filter, chain search)
reproduces the claimed table of kept classes exactly for every size m = 3..13. It also confirms every check I could
run on the claimed size-14 list, and finds no 15-point abstract order type with conv ≤ 1166 among the one-point
extensions of that list. The one link I could not recompute in full within the time budget is the step from 13 to 14
(about 2 h on 4 threads by my measurement). I checked it on two random samples of my own size-13 classes, covering
22.8 % of them, plus a deletion-consistency test of the whole list.

Files: `ot.cpp` (enumerator, chain search, checks), `sa.cpp` (annealing), `witness_check.py`, `geo_conv.py`,
`deletions.py`, and `logs/` with the raw outputs. The runs used successive builds of `ot.cpp`. The builds differ only
in added subcommands, progress output, the pentagon bound, and the vectorised 4-/5-point checks. They gave identical
level sets where they overlapped (section 3).

## 1. The witness (upper bound)

`witness_check.py` (Python, exact integers) on `claims/witness15_1167.txt`:

```
n 15 collinear_triples 0 min_abs_det 67210
by_size_hull [1, 15, 105, 455, 495, 87, 9, 0, 0, 0, 0, 0, 0, 0, 0, 0] total 1167
by_size_tri  [1, 15, 105, 455, 495, 87, 9, 0, 0, 0, 0, 0, 0, 0, 0, 0] total 1167
```

Two independent convexity tests (hull size of each of the 2^15 subsets; no point inside a triangle of three others) agree.
No three points are collinear (smallest |det| = 67210). conv = 1167 under the stated convention (empty set, singletons,
pairs and triples included; 576 + 591). My C++ chirotope-based counter (`ot points`) gives the same 1167 and
c4..c6 = 495, 87, 9.

## 2. The pruning lemma

Checked by hand. All subsets of size ≤ 3 are in convex position, so conv(P) = 576 + Σ_{k≥4} c_k(P) for N = 15. If
conv(P) ≤ T then W_N(P) = Σ_{k=4..8} c_k(P) ≤ Σ_{k≥4} c_k(P) ≤ X. Dropping the terms k > 8 only lowers W, so the
truncation is safe. Convex position of a subset depends only on the subset, also in the abstract setting, where it is
defined by 4-point conditions. So Σ_v c_k(M∖v) = (m−k)·c_k(M). With C(m−1,k)·m/(m−k) = C(m,k):

(1/m)·Σ_v W_{m−1}(M∖v) = Σ_{k=4..min(8,m−1)} C(N,k)/C(m,k)·c_k(M) ≤ W_m(M)

(this is an equality for m ≥ 9; for m ≤ 8 the k = m term drops, which only helps). So some deletion keeps W ≤ X,
and the chain exists. The same argument gives a stronger statement, which I used as a test: **the kept set at size m
equals the set of all m-point classes with W_m ≤ X**, provided the extension step is complete. Every m-class with
W_m ≤ X has a W-ok chain down to size 3. The last step uses conv ≤ T itself, not W, which is correct.

## 3. Validating my own enumerator

`ot.cpp`. Abstract order types are uniform alternating sign maps on triples with every 4-subset acyclic (the circuit
is not constant in sign) and every 5-subset satisfying all five 3-term Grassmann–Plücker relations. One-point
extensions are found by backtracking over all signs χ(a,b,new), checking every 4- and 5-subset that contains the new
point. Canonical form: for each extreme point and each orientation, label the other points in radial order, take the
lexicographically smallest sign string (relabelling plus reflection). The vectorised checks were tested against the
scalar ones in a build that runs both (`-DCHECK_BOTH`), with no mismatch over all types up to 9 points and the
N = 15 chain up to 11 points.

- 5 points: the 264 labelled sign maps that pass GP + acyclicity are exactly the 264 seen among 2·10^6 random integer
  configurations. 4 points: 14 acyclic labelled maps (expected 14).
- Full enumeration without pruning: **1, 2, 3, 16, 135, 3315, 158830, 14320182** classes for n = 3..10. These are the
  known numbers of abstract order types, including the 13 and 10635 non-realizable ones at n = 9 and 10.
- Minimum conv over all abstract 10-point types: **245**, equal to the published f(10). This also confirms the counting
  convention.

## 4. The table of kept classes

(a) **Without the chain**, by counting all classes with W_m ≤ 590 in the full enumeration (`ot stats`):
m = 3..10 → 1, 1, 1, 5, 31, 265, 2873, 39716, identical to the claim.

(b) **My own chain search** for N = 15, T = 1166 (`ot chain 15 1166 ...`). Three code versions gave identical level
sets up to m = 11.

| m | 3 | 4 | 5 | 6 | 7 | 8 | 9 | 10 | 11 | 12 | 13 |
|---|---|---|---|---|---|---|---|---|---|---|---|
| mine | 1 | 1 | 1 | 5 | 31 | 265 | 2873 | 39716 | 381478 | 1775076 | 1971764 |
| claimed | 1 | 1 | 1 | 5 | 31 | 265 | 2873 | 39716 | 381478 | 1775076 | 1971764 |

Step times on 4 threads: 11→12 381 s, 12→13 3473 s.

(c) **Deletion consistency** (`ot deletecheck`): by section 2, every W-ok deletion of a kept class must itself be kept.
- all 1775076 of my level-12 classes: every W-ok 11-point deletion is in my level 11 (0 missing);
- 300000 random classes of my level 13: every W-ok deletion is in my level 12 (0 missing).

## 5. The claimed size-14 list

`ot checklist claims/survivors14_T1166.txt 15 1166 1168 4`:

```
lines 89380 invalid 0 convMismatch 0 W>X 0 duplicates 0 distinct 89380
max W = 14174160/24024 = 590.0000 (X=590)
conv histogram: 884:1 885:3 886:13 887:56 888:121 889:539 890:1197 891:2448 892:6282 893:12376 894:24475 895:30465 896:10827 897:577
```

Every line is a valid uniform acyclic chirotope (all 4- and 5-subsets checked). The stated conv is right on every
line, W_14 ≤ 590 on every line, and the 89380 classes are pairwise non-isomorphic.

- **Against my level 13**: for each of the 89380 classes, all of its W-ok 13-point deletions are in my independently
  computed level 13 (0 missing), and each has at least one.
- **Sampled completeness of the 13→14 step** (the one step not recomputed in full). I extended random disjoint
  samples of my level-13 classes and compared with the list:
  - sample 1: 150000 classes (7.6 %) → 41234 distinct 14-classes with W ≤ 590, **all in the list** (A−B = 0);
  - sample 2: 300000 further classes, disjoint from sample 1 → 63517 distinct 14-classes, **all in the list**;
  - together: 450000 of 1971764 level-13 classes (22.8 %) reach 76555 distinct 14-classes, 85.7 % of the list, with
    **0 outside it**.
  Estimated cost of the full step on 4 threads: 1971764 / ~270 classes per second ≈ 2 h.
- **Witness deletions**: 9 of the 15 deletions of the witness have W_14 ≤ 590 (W = 582.5–588.5), and all 9 are in
  the list. The other 6 have W_14 = 592.6 or 604.9 and are not.

## 6. The last step (14 → 15)

All one-point extensions of all 89380 listed classes, keeping conv ≤ 1168 (691 s):

```
extension to 15 with conv <= 1168: classes 26
  ext classes conv 1167 : 3
  ext classes conv 1168 : 23
```

**No extension has conv ≤ 1166.** As a positive control, the witness's class is one of the three classes with
conv 1167 (checked by canonical form).

## 7. Heuristic search for a counterexample

`sa.cpp`, simulated annealing on integer points in [0, 10^6]^2, exact orientation tests:
- 2 runs × 5·10^6 moves from the witness: nothing below 1167; 26 distinct sets with conv ≤ 1168 recorded;
- 2 runs × 2·10^7 moves from random starts reached only 1171 and 1188 (this simple annealer is weak at 15 points; it
  adds little beside sections 4–6);
- 3 runs at 14 points from random starts (best conv 888) recorded 600000 realizable 14-point sets. Of these, 301422
  have W_14 ≤ 590, falling into 321, 300 and 322 distinct classes per run, and **every one is in the claimed list**.
  No set with W_14 > 590 is in the list. This is a completeness check on realizable instances found independently.
- Cross-check of the counter: 20 random 10-point integer sets, with C++ chirotope-based c4..c8 and conv equal to
  `geo_conv.py`'s geometric (hull) count on every set.

## 8. Side observation (does not affect the claim)

The abstract search reaches values below the published realizable minima: the list contains 14-point abstract types
with conv 884 and 885 (published f(14) = 886), and my chain met abstract 12- and 13-point types with conv 486 and 661
(published f(12) = 487, f(13) = 662). Either these types are not realizable, or the published values for 12–14 are
too high. The claim's lower bound is stated for abstract types, so this only makes the lower bound stronger. The
upper bound rests on the explicit witness.

## Residual risk

The 13→14 step was checked by samples covering 22.8 % of level 13, and by deletion consistency, but not in full. A
14-class with W ≤ 590 missing from the list would make the last step incomplete. Such a class would have to arise
only from level-13 parents outside both samples. With ≈ 2 h on 4 threads (`ot chain 15 1166 14 4 c15 13`, then
`ot compare c15/level14.bin their14.bin`) the step can be closed completely.

VERDICT: NO REFUTATION FOUND
