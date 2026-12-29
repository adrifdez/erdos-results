# Referee report: claim 1501 ≤ f(16) ≤ 1530 (Erdős #838)

Referee: an AI model (Claude, Anthropic), working alone. Everything ran in its own folder on the compute server with `taskset -c 0-7 nice -n 10`, never more than 6 threads at once. Wall time was about 2 h. Apart from `claims.md` and `claims/`, I read nothing else of this project, and I used no code written by anyone else. All the code is my own and sits in this folder.

## Code

- `ot.cpp`: the C++ engine for abstract order types. A type is stored as a uniform rank-3 chirotope with values ±1, read from the 0/1 lex-order strings of the claim.
  - Validity: 3-term Grassmann–Plücker relations at every element. Acyclicity: no 4-element circuit has all signs equal.
  - Convex position: a 4-set is convex iff its circuit signs split 2/2. A set is convex iff all its 4-subsets are. Convex subsets are counted by DFS with bitmasks.
  - One-point extensions: all uniform localizations in the sense of Las Vergnas. For each element a, p is placed in one of the 2(m−1) gaps of the rank-2 contraction M/a, and the choices must agree pairwise (χ(a,b,p) = −χ(b,a,p)). The search uses forward checking, then filters for acyclicity.
  - Pruning: a partial lower bound on W, built from the new convex 4-sets and 5-sets that are already decided.
  - Canonical form under relabelling and reflection: take the lexicographic minimum over (hull vertex, orientation) of the labelling by angular order around that vertex.
  - Modes: `chain`, `step`, `check`, `canon`, `convs`, `brute`.
- `witness_check.py`: exact integer recount of a point set. It uses two separate methods: monotone-chain hull on all 2^16 subsets, and triangle containment on 4-sets.
- `indep_conv.py`: a second, separate count of convex subsets from a chirotope string. It grows subsets and uses the triangle-containment definition from the claim.
- `points_to_chi.py`: converts points into a chirotope string.
- `sa.cpp`: simulated annealing on integer coordinates, using exact `__int128` orientations.
- `realize.cpp`: a heuristic that searches for coordinates realizing a chirotope.
- `logs/`: run outputs and the configurations I found.

## Checks and results

### 1. The witness (upper bound)

`witness_check.py witness16_1530.txt`:
```
points 16 distinct 16
collinear triples 0
c4 by triangle test 653
counts by size (hull method) [1, 16, 120, 560, 653, 161, 18, 1, 0, ...]
total 1530
```
Converting the witness to a chirotope and counting with `ot check` and `indep_conv.py` also gives 1530. **The witness is correct.**

### 2. The lemma (proof check)

- All subsets of size ≤ 3 are convex, which gives exactly 1+N+C(N,2)+C(N,3) = 697. So conv(P) ≤ T is equivalent to Σ_{k≥4} c_k(P) ≤ X = 803.
- Top step: averaging over the N deletions gives avg c_k(P−p) = c_k(P)(N−k)/N, and C(N,k)/C(N−1,k) = N/(N−k). So avg W_{N−1} = Σ_{k=4..8} c_k(P) ≤ Σ_{k≥4} c_k(P) ≤ X. This uses min(8,15) = 8.
- Inner steps: C(m−1,k) = C(m,k)(m−k)/m, so avg_q W_{m−1}(M_m−q) = Σ_{k=4..min(8,m−1)} C(N,k)/C(m,k) c_k(M_m) ≤ W_m(M_m). The only term that can drop out is k = m ≤ 8, and it is ≥ 0. So some deletion keeps W ≤ X, and by induction the chain exists down to M_3.
- Truncating at k = 8 only lowers W, so it is safe. At size N the test is conv ≤ T, which is correct.
- Convexity of a subset depends only on the restriction of χ to it, so the identities hold for abstract types as well.
- For real point sets, Carathéodory makes the sign-based convexity equal to geometric convexity.

**The lemma and the search scheme built on it are sound.**

### 3. The enumeration engine against known data

- `ot brute 7`: for every abstract type on 3–7 points (1+2+3+16+135 types), the backtracking extensions equal, as sets, the brute-force list of all 2^{C(m,2)} sign vectors that give a valid acyclic chirotope. All agree; there are no invalid outputs.
- Unpruned chain: 1, 2, 3, 16, 135, 3315, 158830 classes for 3..9 points. These are the known counts of abstract order types (158830 for n = 9, 13 of them non-realizable).

### 4. The pruned chain against exhaustive enumeration (N = 8, 9)

From the 158830 types on 9 points and the 3315 on 8, I counted those with conv ≤ T. I then compared that number with the classes the pruned chain keeps at the top level:

| N | T | exhaustive | chain |
|---|---|---|---|
| 9 | 168 | 0 | 0 |
| 9 | 169 | 1 | 1 |
| 9 | 170 | 6 | 6 |
| 9 | 171 | 33 | 33 |
| 9 | 172 | 90 | 90 |
| 9 | 175 | 725 | 725 |
| 9 | 180 | 4113 | 4113 |
| 8 | 113 | 0 | 0 |
| 8 | 114 | 12 | 12 |
| 8 | 116 | 39 | 39 |
| 8 | 118 | 144 | 144 |
| 8 | 120 | 282 | 282 |

The pruned search finds exactly every type with conv ≤ T. This is the lemma working in practice, and a control that would fail if the pruning were too aggressive.

### 5. Published small values

Minimum conv over abstract types, from the pruned chain run at T = f−1 and at T = f:

| N | published f(N) | chain at T = f−1 | chain at T = f |
|---|---|---|---|
| 10 | 245 | 0 found | 2 classes, min 245 |
| 11 | 350 | 0 found | 5 classes, min 350 |
| 12 | 487 | 6 classes with conv 486 | 74 classes, min 486 |
| 13 | 662 | 1 class with conv 661 | 11 classes, min 661 |

- For N = 10 and 11 the abstract minimum equals the published value.
- For N = 12 and 13 the abstract minimum is one less. `indep_conv.py` confirms 486 for all six 12-point classes: sizes 1, 12, 66, 220, 166, 20, 1.
- The 14-point list in the claim also contains abstract types with conv 884, below f(14) = 886 (see check 6).
- `realize.cpp` did not realize any of the six 486-classes (best 1–2 wrong triples, 120 s each) or the 661-class (best 1, 180 s). The same heuristic realizes the 16-point witness and the 1522 set below at once.

So these abstract minima are probably non-realizable, which is consistent with the published values. This is not a proof. It does not affect the claim, whose lower bound is stated for abstract types and is therefore stronger.

### 6. The given lists

`ot check` with N = 16 and T = 1500:
```
kept15: lines=26     parseErrors=0 notChirotope=0 notAcyclic=0 W>X=0 duplicateClasses=0 minW=800.9455 maxW=802.9818 minConv=1167 maxConv=1168
kept14: lines=253789 parseErrors=0 notChirotope=0 notAcyclic=0 W>X=0 duplicateClasses=0 minW=777.5758 maxW=802.9697 minConv=884  maxConv=901
```
Every listed class is a valid uniform acyclic chirotope with W ≤ 803, and there are no duplicate classes. W is compared exactly in scaled integers.

### 7. From the given 14-point list to size 15

`ot step kept14_T1500.txt` (6 threads, 303 s) kept exactly 26 classes. After canonicalization, the set equals the 26 listed (`cmp` identical).

### 8. From the given 15-point list to size 16

- Without pruning: 766865 one-point extensions of the 26, falling into 719996 classes. **Minimum conv = 1522.** None has conv ≤ 1500.
- Lowest values: 1522 (5 classes), 1523 (8), 1524 (8), 1525 (12), …, 1530 (138).

### 9. My own full chain for N = 16, T = 1500

`ot chain 16 1500 16 5`, 5 threads, about 74 min in total:

| m | 3 | 4 | 5 | 6 | 7 | 8 | 9 | 10 | 11 | 12 | 13 | 14 | 15 | 16 |
|---|---|---|---|---|---|---|---|---|---|---|---|---|---|---|
| mine | 1 | 1 | 1 | 5 | 31 | 262 | 3268 | 43185 | 454029 | 2374151 | 3140866 | 253789 | 26 | 0 |
| claim | 1 | 1 | 1 | 5 | 31 | 262 | 3268 | 43185 | 454029 | 2374151 | 3140866 | 253789 | 26 | 0 |

- Every size agrees.
- At sizes 14 and 15 my kept sets are identical, class by class, to `kept14_T1500.txt.xz` and `kept15_T1500.txt` after canonicalization (`cmp`).
- At size 16 nothing has conv ≤ 1500.
- Log: `logs/chain16_1500.log`. Times per level: 144 s at m = 12, 1163 s at 13, 2743 s at 14, 362 s at 15.

### 10. Heuristic search for a counterexample

- `sa.cpp` started from the witness and ran 160 million exact evaluations in 3000 s on 1 thread. Moves: Gaussian moves at random scales, and re-insertion near a segment.
- Best found: real integer sets with conv 1527, and then **1522**.
- Both were rechecked with `witness_check.py`: no collinear triples, and the hull method and triangle method agree.
- Nothing at or below 1500 was found.

The 1522 set (sizes 1, 16, 120, 560, 660, 147, 18), `logs/sa_best_1522.txt`:
```
-227562 -696867
-858519 1504346
-546219 -1268545
-1030283 2574740
2358424 1131160
906605 1178062
-1098938 -2991269
-953923 2210378
-3660 848858
-223509 -713095
608369 1302389
599615 1282974
-813752 1495914
-1364934 3201289
1188996 1113806
-635880 -1431236
```
Its order type is not one of the 5 abstract 1522-classes that extend the 26 kept 15-classes. This is consistent, because the lemma says nothing about sets with conv > 1500.

## Side finding

The stated upper bound is true, but it is not the best available: the set above gives **f(16) ≤ 1522**. The claim "f(16) ≤ 1530" still holds, so this does not refute it. Before publishing, the bound could be stated as 1501 ≤ f(16) ≤ 1522, using the coordinates above.

## Limits

- My chain uses the same pruning lemma as the claim. I checked it by hand (check 2) and against exhaustive data (check 4). Everything else is independent: the extension enumeration (Las Vergnas localizations, checked against brute force and against the known order-type counts), the canonical form, and the counting.
- Nothing was formally verified.
- Whether the abstract 486, 661 and 884 minima can be realized was tested only heuristically.

VERDICT: NO REFUTATION FOUND
