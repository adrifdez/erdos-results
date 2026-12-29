# Erdős problem 838: f(15) = 1167 and 1501 ≤ f(16) ≤ 1522

## Statement

For a finite set P of points in the plane with no three on a line, let conv(P) be the number of subsets of P in convex position, counting the empty set, the singletons and the pairs, as in [Formal Conjectures](https://github.com/google-deepmind/formal-conjectures/blob/main/FormalConjectures/ErdosProblems/838.lean) (`numConvexSubsets`). Let f(n) be the minimum of conv(P) over all such sets of n points. Problem #838 (Erdős and Hammer) asks to estimate f(n), in particular whether log f(n) / (log n)² tends to a constant; Erdős showed that f(n) lies between n^(c₁ log n) and n^(c₂ log n). There is no prize, and the problem is open. This folder computes one finite value and bounds the next one:

    f(15) = 1167,    1501 ≤ f(16) ≤ 1522.

Every subset of at most 3 points is in convex position, so a set of 15 points has at least 1 + 15 + 105 + 455 = 576 convex subsets; f(15) = 1167 says that the best 15-point sets have 591 convex subsets of 4 or more points. Counted as convex polygons (convex subsets of at least 3 points, the convention of Erdős Problem a Day), this is 1046.

The sections from "What was known" to "How to check" are about f(15). The bounds for 16 points, obtained later with the same method and the same two programs, have their own section, "f(16): 1501 ≤ f(16) ≤ 1522", after them.

## What was known

| n | f(n) (subsets) | convex polygons | source |
|---|---|---|---|
| 3 … 9 | 8, 15, 27, 45, 73, 114, 169 | 1, 4, 11, 23, 44, 77, 123 | Erdős Problem a Day, [report on #838](https://erdosproblemaday.com/report/838) |
| 10, 11 | 245, 350 | 189, 283 | Savova, [erdos-838-convex-subsets](https://github.com/NikolSavova/erdos-838-convex-subsets) (stated there without the empty set: 244 and 349) |
| 12, 13, 14 | 487, 662, 886 | 408, 570, 780 | Arun, [erdos-838-convex-polygon-minima](https://github.com/rohanarun/erdos-838-convex-polygon-minima), version 1.2.0 |
| 15 | 1157 ≤ f(15) ≤ 1171 | 1036 … 1050 | Txena, Erdős Problem a Day submission [ktwvp6](https://erdosproblemaday.com/submission/ktwvp6) (27 December 2026) and [erdos-838-partial](https://github.com/iamtxena/erdos-838-partial) |

Txena's lower bound comes from a deletion-chain search over abstract order types with threshold T = 1156; the upper bound is a 15-point set found by simulated annealing, with convex-subset counts 1, 15, 105, 455, 489, 98, 8. Txena's write-up states that the exact value of f(15) is not determined. The other repositories we found on #838 deal with the asymptotics or with Lean formalisations and give no finite value for 15 points.

Novelty searches on 29 December 2026, 06:18–07:49 and again 13:35–13:44 UTC (the problem page and submissions on erdosproblemaday.com, the repositories of the authors above and every GitHub repository found for "erdos 838", teorth/erdosproblems, Formal Conjectures, OEIS, arXiv, DataCite, Zenodo and web searches) found no other value or bound for f(15).

## Result

    f(15) = 1167   (1046 convex polygons).

- **Upper bound.** The 15 integer points in `data/witness15_1167.txt` have no three on a line and exactly 1167 convex subsets: 1, 15, 105, 455, 495, 87, 9 of sizes 0 to 6, none larger. Three scripts recount this exactly, with integer arithmetic and three different convexity tests.
- **Lower bound.** No abstract order type on 15 points (uniform acyclic rank-3 chirotope, a class that contains every set of points in general position) has 1166 or fewer convex subsets. Two exhaustive searches, written separately, show this, and they agree on every intermediate count.

This moves both published bounds: the lower bound from 1157 to 1167, the upper bound from 1171 to 1167. With the published values, f(3), …, f(15) = 8, 15, 27, 45, 73, 114, 169, 245, 350, 487, 662, 886, 1167.

**The minimizers.** Run at T = 1167, program 1 finds exactly three abstract classes on 15 points with conv ≤ 1167, all with conv = 1167 and the same profile 495, 87, 9 (`data/first/n15_t1167_size15.txt`). Program 2, run separately at T = 1167 (1 h 40 min on 4 threads, 1.8 GB), keeps the same number of classes at every size and the same three classes at size 15: program 1's three, passed through program 2's `canon.py`, equal program 2's list (`data/second/n15_t1167/kept_15.txt`, `logs/second/main/n15_t1167.log`). The first of the three is the order type of the witness. The other two were not realized by our numerical realizer (simulated annealing on the orientation signs, 2 seeds × 150 s each). That proves nothing about them: they may or may not be realizable. So between one and three order types of 15 points (up to reflection) attain f(15), and we do not claim a number.

## Method

### Abstract order types

Label the points 0 … m−1. A labelled abstract order type is an alternating map χ from ordered triples to {+1, −1} such that every 4-subset is acyclic and every 5-subset satisfies the three-term Grassmann–Plücker relations (for each element x and the other four y1 … y4, the signs χ(x,y1,y2)χ(x,y3,y4), −χ(x,y1,y3)χ(x,y2,y4), χ(x,y1,y4)χ(x,y2,y3) are not all equal). Points in general position, with χ the orientation of each triple, give one. A subset is in convex position if none of its 4-subsets has one point inside the triangle of the other three, read from the signs; for real points this is the usual notion. Types are identified up to relabelling and reflection (χ → −χ), and c_k(M) denotes the number of convex k-subsets of M. Since every point set gives a type with the same convex subsets, f(N) ≥ min conv(M) over all abstract types M on N points.

### The deletion-chain lemma

Fix N = 15 and a threshold T, put X = T − 576, and for a type M on m ≤ N points

    W_m(M) = Σ_{k=4..8} C(N,k) / C(m,k) · c_k(M)    (terms with k > m omitted).

**Lemma.** If a type P on N points has conv(P) ≤ T, there is a chain P = M_N ⊃ M_{N−1} ⊃ … ⊃ M_3, each obtained from the previous one by deleting one point, with W_m(M_m) ≤ X for every m.

*Proof sketch.* Convex position of a subset depends only on the subset, so a convex k-set of M survives exactly m − k of the m one-point deletions: Σ_p c_k(M − p) = (m − k) c_k(M). With C(m−1, k) = C(m, k)(m − k)/m this gives

    (1/m) Σ_p W_{m−1}(M − p) = Σ_{4 ≤ k ≤ min(8, m−1)} C(N,k)/C(m,k) · c_k(M) ≤ W_m(M),

with equality for m ≥ 9; for m ≤ 8 the non-negative term k = m is lost. So some deletion has W_{m−1} ≤ W_m. At the top, W_N(P) = Σ_{k=4..8} c_k(P) ≤ conv(P) − 576 ≤ X. Repeat down to 3 points. ∎

So the search grows types from 3 points, keeping at each size m < N the classes with W_m ≤ X that extend a kept class by one point, and at size N the classes with conv ≤ T. If nothing survives at size N, then f(N) > T. The condition W_m ≤ X weakens as T grows, so the kept families grow with T: the run at T = 1166 decides every threshold below it. Full proofs, including the truncation at k = 8, are in `second/README.md`, section 2; the referee checked the lemma by hand.

### Two programs

- **Program 1** (`first/chain_search.cpp`) implements the method described in Txena's write-up: it was written from scratch here, and no code by others was run. For each old point i, the new point t is placed by choosing its row R_i = {j : χ(i, t, j) = +1} among the 2(n − 1) angular sectors of i (n old points). Pairs of rows must agree on χ(i, j, t) and keep each 4-set {i, j, k, t} acyclic, a binary constraint problem solved smallest domain first. It prunes with a lower bound on W from a per-row count of the new convex 4-sets and a per-pair count of the new convex 5-sets. At each leaf it checks every Grassmann–Plücker relation and every 4-set containing t, recounts the new convex 4- to 8-sets directly, and aborts if the direct counts of 4- and 5-sets differ from the predicted ones. That never happened, and the leaf check never rejected anything (`invalid=0` in every run). Canonical form: the lexicographically least orientation string over extreme points and both orientations, with the other points in angular order. Exact 64-bit arithmetic, weights scaled by the lcm of the C(m, k).
- **Program 2** (`second/search.cpp`, with its own README) was written by another instance from the one-page specification `SPEC.md`, without seeing program 1. It assigns the unknown signs χ(i, j, z) one pair at a time, in colex order, trying both signs, and checks each 4-set and each 5-set relation as soon as all its signs are known. It keeps the exact score of the convex sets already decided, and its lookahead bounds for undecided 4-sets use the sector lemma, which it proves; a control run without the lookahead gives the same results. At each leaf it recounts all convex subsets and stops if the recount differs from the accumulated score. Its README proves that the extension step reaches every one-point extension, that each pruning is sound, and that its canonical form identifies exactly the isomorphic types.

They share the definitions, the lemma and the idea of a canonical form, nothing else. The canonical forms turned out to coincide (both programs chose the least string over extreme points with angular labelling), so their lists can be compared directly; they were also compared through program 2's separate Python canonizer.

## Checks

### Per-size counts at T = 1166 (N = 15, X = 590)

Classes kept at each size, and the labelled one-point extensions that pass the threshold before deduplication. That second count is an isomorphism invariant of the parent list, so it does not depend on which representative a program stores.

| m | classes, program 1 | classes, program 2 | passing extensions, program 1 | passing extensions, program 2 | classes, referee |
|---:|---:|---:|---:|---:|---:|
| 4 | 1 | 1 | 4 | 4 | 1 |
| 5 | 1 | 1 | 12 | 12 | 1 |
| 6 | 5 | 5 | 26 | 26 | 5 |
| 7 | 31 | 31 | 258 | 258 | 31 |
| 8 | 265 | 265 | 1,822 | 1,822 | 265 |
| 9 | 2,873 | 2,873 | 19,374 | 19,374 | 2,873 |
| 10 | 39,716 | 39,716 | 262,068 | 262,068 | 39,716 |
| 11 | 381,478 | 381,478 | 2,771,641 | 2,771,641 | 381,478 |
| 12 | 1,775,076 | 1,775,076 | 13,578,805 | 13,578,805 | 1,775,076 |
| 13 | 1,971,764 | 1,971,764 | 15,705,097 | 15,705,097 | 1,971,764 |
| 14 | 89,380 | 89,380 | 755,360 | 755,360 | list checked, see below |
| 15 | **0** | **0** | 0 | 0 | **0** from the list |

Program 1: `logs/first/n15_t1166.log` (520 s wall on 7 threads, 3,582 CPU s, 3.1 GB). Program 2: `logs/second/main/n15_t1166.log` (1 h 21 min on 4 threads, 19,338 CPU s, 1.7 GB). Referee: `review/referee/logs/c15.log`, `c15b.log`; its passing counts at sizes 4 … 13 are also the same.

### The 14-point lists

The 89,380 classes of size 14 are the same set in both programs: `data/first/n15_t1166_size14.txt.xz` and `data/second/n15_t1166/kept_14.txt.xz` are identical after sorting, program 1's list passed through program 2's `canon.py` equals program 2's list, and a third invariant (the number of convex 4-sets and the sorted depths of the points, `compare/signature.py`) gives the same multiset, 47,448 distinct values (`compare/run.out`). Both programs report the same conv histogram at size 14, starting 884: 1, 885: 3, 886: 13. That matches Arun's 14-point search: four candidates below 780 polygons and thirteen at 780, all but one excluded there by determinant certificates.

### T = 1167 and other thresholds

| m | 10 | 11 | 12 | 13 | 14 | 15 |
|---|---:|---:|---:|---:|---:|---:|
| program 1, T = 1167 | 40,894 | 414,683 | 1,996,742 | 2,508,131 | 141,133 | 3 (all conv 1167) |
| program 2, T = 1167 | 40,894 | 414,683 | 1,996,742 | 2,508,131 | 141,133 | 3 (all conv 1167) |

Program 1 at T = 1167: 696 s wall, 4,415 CPU s, 3.7 GB (`logs/first/n15_t1167.log`). Sizes 4 … 9 are as at T = 1166. Program 2's first run at T = 1167 was stopped after size 12, where it agrees with program 1 (`logs/second/main/n15_t1167_stopped_after_level12.log`).

The 141,133 classes of size 14 at T = 1167 are also the same set in both programs: program 1's list passed through program 2's `canon.py` equals program 2's (`compare/run1167.sh`, `compare/run1167.out`; lists in `data/first/` and `data/second/n15_t1167/`).

Program 1 was also run at T = 1156, 1160, 1165 (0 classes at size 15) and T = 1171: 550 classes, with conv 1167: 3, 1168: 23, 1169: 19, 1170: 157, 1171: 348 (`data/candidates15_T1171.txt`, sorted by conv; `logs/first/`). Its first three lines are the three classes of T = 1167. The T = 1171 list contains the class of Txena's 1171 witness (line 223), of our 1167 witness (line 1) and of a 1168 witness (`data/witness15_1168.txt`, line 10).

### Controls

Program 1 (`first/controls.sh`, logs in `logs/first/controls/`, rerun with the source of the main runs): the unrestricted counts of abstract order types for n = 4 … 9 are 2, 3, 16, 135, 3315, 158830, and the minimum conv at 9 points is 169 (123 polygons, as in the EPAD report); N = 10 with T = 244 leaves nothing and T = 245 leaves 2 classes, both with 245; N = 11 with T = 349 nothing and T = 350 five, all with 350; N = 12 with T = 486 six classes with 486, one below the published f(12) = 487 (so, if that value is right, none of them is realizable); N = 14 with T = 886 gives the histogram 884: 1, 885: 3, 886: 13 at size 14 (80 s on 4 threads). Control that must fail, and does: the weight C(N+1, k) in place of C(N, k) (`first/chain_search_brokenweight.cpp`) leaves nothing for N = 10, T = 245, for N = 11, T = 350 and for N = 12, T = 487. Kept: at T = 1156 the classes and the leaves at every size are exactly Txena's published table ("patterns kept" 1, 1, 5, 26, 228, 2675, 27086, 190939, 491451, 165618, 192, 0 and "assignments reached" 4, 12, 26, 236, 1530, 17494, 194785, 1530621, 5008287, 2757487, 38469, 0; `logs/first/n15_t1156.log`). The pair T = 1166 (nothing) and T = 1167 (three classes, the witness's among them) is a negative and a positive control at the threshold itself.

Program 2 (`logs/second/controls/summary.txt`, `second/README.md`, section 7):

- unrestricted counts 2, 3, 16, 135, 3315, 158830 for n = 4 … 9, also with the slow scalar checks and with the sector lemma verified at every leaf;
- f(10): T = 244 nothing, T = 245 two classes; f(11): T = 349 nothing, T = 350 five; N = 12, T = 486: six classes with 486; N = 13, T = 662: 661: 1, 662: 10; N = 14, T = 886: 884: 1, 885: 3, 886: 13;
- the lookahead bounds switched off give the same kept classes at N = 12 and 13;
- at T = 1156 the same per-size classes as Txena's table;
- `recount.py` (convex hulls) agrees with the search on 30 random integer sets of 8 … 15 points, and both reject three collinear points; `canon.py` fixes every listed string and maps relabelled and reflected copies back.

Controls that must fail, and do: a wrong weight C(N+1, k) and a strict threshold (conv < T) each wipe out the survivors of f(10), f(11) and N = 12; dropping the extensions where the new point is extreme gives 1, 1, 6, 49, 1178, 55239 instead of the unrestricted counts; never trying −1 for the last pair gives 2, 3, 15, 133, 3272, 157527 and only 1 class at N = 10, T = 245. Some breaks leave some controls unchanged, and the logs say so: dropping the extreme-point extensions leaves N = 10, T = 245 as it was (it does change the unrestricted counts); dropping the branch χ(0, 1, z) = −1 changes nothing (every class is still reached through another labelling), nor does skipping the Grassmann–Plücker relations at the new point (no invalid type appears, as single-element extension theory predicts; the program keeps those relations).

### The witness

    (1000000, 0) (666409, 647141) (568938, 317699) (528516, 221289) (526614, 217427)
    (642356, 164239) (648199, 161312) (633773, 167384) (692414, 139993) (528158, 214189)
    (525586, 165535) (509058, 164815) (498882, 165049) (420671, 166700) (0, 166965)

All 455 orientation determinants are non-zero, the smallest in absolute value being 67,210. The counts 1, 15, 105, 455, 495, 87, 9 (total 1167) come out of `first/check_witness.py` (affine dependence of each 4-set, and point in triangle), `second/recount.py` (convex hull of each subset) and the referee's `review/referee/witness_check.py` (hull and triangles). `first/witness_class.py` finds its order type at line 1 of `data/first/n15_t1167_size15.txt`. It was found by `first/realize.cpp`: simulated annealing on the number of wrongly signed triples for that class, then rounding to integers and an exact check (`logs/first/realize1167.log`).

Of the 202 classes of the T = 1171 list with conv ≤ 1170, the realizer (6 s each) realized 5: lines 10 (1168) and 52, 53, 71, 72 (1170). In `logs/first/realize15.log` entry 1 is Txena's witness as a control and entry i + 1 is line i of the list. The three classes with 1167 were then retried with 2 seeds × 150 s; only line 1 was realized.

## Referee

A separate instance was given the claim, with program 1's per-size table at T = 1166, the witness and the 89,380-class list (`review/claims.md`, `review/claims/`), not the code and not the results at T = 1167, and asked to refute the claim. Its report is `review/referee/REPORT.md`, with its code (`ot.cpp`, `sa.cpp`, scripts) and logs. It found no refutation:

- the witness checks with exact integers, by two convexity tests and by its own chirotope counter;
- it checked the lemma by hand;
- its own enumerator gives 1, 2, 3, 16, 135, 3315, 158830, 14320182 abstract order types for n = 3 … 10, and minimum conv 245 at n = 10;
- its own chain search reproduces the kept classes at T = 1166 for every m = 3 … 13; every W-light deletion of all its 12-point classes, and of 300,000 of its 13-point ones, is in the previous level;
- the 14-point list: 89,380 valid chirotopes, conv right on every line, W_14 ≤ 590, pairwise non-isomorphic; every W-light 13-point deletion of each class is in its own level 13; extending random samples of 22.8 % of its level 13 gives only classes in the list;
- extending all 89,380 classes by one point in every way: none has conv ≤ 1166, three have 1167 (the witness's class among them) and 23 have 1168, the same numbers as program 1 at T = 1171;
- simulated annealing from the witness and from random starts found nothing below 1167; 301,422 realizable 14-point sets with W_14 ≤ 590 found by annealing all fall in classes of the list.

The one step it checked by samples only is 13 → 14. Its full rerun of that step with its own code (`review/referee/ot.cpp`, SHA-256 b02bc6af…, named `ot_v6.cpp` in the provenance file; 2 h 7 min on 4 threads, 0.14 GB) extends all 1,971,764 of its level-13 classes and keeps exactly 89,380 classes of 14 points, the same set as the list: `ot compare` reports 0 classes in either difference (`review/referee/logs/full_level14.log`, `full_level14_compare.txt`, `full_level14_provenance.txt`). So the referee reproduced every level of the chain on its own, from 3 points to 15.

## Limits

- There is no proof certificate. The lower bound rests on the correctness of exhaustive programs: program 2 proves its steps in its README; program 1 has no written proof, only its internal checks; the referee's code is a third implementation. All three use the same definition of abstract order types and the same lemma.
- Program 1 follows the method of Txena's write-up, so it is not independent of that method; program 2 and the referee's search are.
- The search is over abstract order types; its lower bound holds for them, which is stronger than for point sets.
- We do not claim how many order types attain 1167, only that one does and that at most three abstract classes can.
- This part claims nothing for n ≥ 16; 16 points are treated in the section "f(16)" below.

## Data

- `data/witness15_1167.txt`, `data/witness15_1168.txt`: integer points, one `x y` per line.
- `data/first/`: program 1's lists, one class per line as `m conv bits`, where bits gives χ(a, b, c) for a < b < c in lexicographic order, 1 for counterclockwise: size 14 at T = 1166 (89,380 lines) and T = 1167 (141,133 lines), xz-compressed, and size 15 at T = 1167 (3 lines).
- `data/second/`: program 2's tables and lists (bits only) at T = 1156 and 1166, and the table of its stopped T = 1167 run.
- `data/candidates15_T1171.txt`: program 1's 550 classes of size 15 at T = 1171.
- `logs/first/`: program 1's runs; `provenance.txt` is the SHA-256 of `first/chain_search.cpp` as run at T = 1166 and 1167. The runs at T = 1156, 1160, 1165 and 1171 were made earlier in the study, and their source hash was not recorded. `realize*.log`: the realizer.
- `logs/second/`: program 2's controls and main runs. `compare/`: the comparison of the 14-point lists.
- `SPEC.md`, `review/claims.md` and `review/referee/REPORT.md` are as given or written, except that the paragraphs on the compute server are reworded and the referee's model version is replaced by "Claude, Anthropic". In `second/README.md` the paths to logs and data follow this folder's layout. In `second/controls.sh` and `second/run_main.sh` the `taskset` prefix became the variable `TS`, with the same default. `compare/run.sh` reads this folder's files; rerun here, it gives the same output. `first/witness_class.py` was written for this folder.

## How to check

Python 3 only (seconds):

    python3 first/check_witness.py data/witness15_1167.txt                          # 0.5 s
    python3 second/recount.py data/witness15_1167.txt                               # 0.3 s
    python3 review/referee/witness_check.py data/witness15_1167.txt                 # 2 s
    python3 first/witness_class.py data/witness15_1167.txt data/first/n15_t1167_size15.txt
    python3 first/witness_type.py        # Txena's witness: 1171, and its class (line 223 of data/candidates15_T1171.txt)
    cmp <(xz -dc data/first/n15_t1166_size14.txt.xz | awk '{print $3}' | sort) <(xz -dc data/second/n15_t1166/kept_14.txt.xz | sort) && echo identical
    bash compare/run.sh                  # canonical forms and invariants of both lists, 2 min 20 s on 4 cores

The last step 14 → 15 from the published list, with the referee's code (691 s on 4 threads for the extension; its compiler flags were not recorded):

    cd review/referee && g++ -O3 -march=native -std=c++17 -pthread -o ot ot.cpp
    xz -dc ../claims/survivors14_T1166.txt.xz > list14.txt && ./ot checklist list14.txt 15 1166 1168 4 list14.bin

The full searches (times on a shared 8-core server):

    cd first && bash run.sh               # from this folder; program 1 at T = 1166 and 1167, 7 threads: 9 + 12 min, 3.7 GB
    cd second && g++ -O3 -march=native -std=c++17 -pthread -o search search.cpp && ./search 15 1166 4 out1166   # 1 h 21 min on 4 threads
    cd second && TS= bash controls.sh     # program 2's controls (after compiling as above), about 11 min on 4 threads

## f(16): 1501 ≤ f(16) ≤ 1522

### Statement

The quantity is the same f as above, now for 16 points. A set of 16 points has 1 + 16 + 120 + 560 = 697 subsets of at most 3 points, all in convex position. We show

    1501 ≤ f(16) ≤ 1522   (1364 to 1385 convex polygons),

so the best 16-point sets have between 804 and 825 convex subsets of 4 or more points. The exact value is not determined.

### What was known

We found no published value or bound for 16 points. The novelty searches made for f(15) on 29 December 2026 (06:18–07:49 and 13:35–13:44 UTC, sources listed above) also looked for 16 points: the cloned #838 repositories contain no finite value for 16 points (searched for "f(16)", "sixteen" and similar), and the web searches, one of them with "f(16)", found nothing for this quantity.

A new search on 29 December 2026, 18:47–19:26 UTC, found no value or bound for 16 points under any convention (with or without the empty set, singletons and pairs) and no newer result for 15 points. It covered the erdosproblemaday.com pages for #838 and the list of recent submissions, GitHub repositories, arXiv listings, DataCite (Zenodo), the OEIS (data mirror), and the references named in earlier submissions and reviews. Results for a single size k are much weaker: the rectilinear crossing number of K₁₆ is 603 (OEIS A014540), so c₄ ≥ 603 for every 16-point set, and the least number of convex pentagons in 16 points is reported as 112 (Subercaseaux, Mackey, Heule and Martins, 2024). With the 697 sets of at most 3 points they give only conv ≥ 1412. The witness below has c₄ = 653 and c₅ = 161.

Our value f(15) = 1167 gives a weak lower bound at once. Let P be a set of 16 points (or an abstract order type on 16 points) and c_k = c_k(P). A convex k-subset of P survives in exactly 16 − k of the 16 one-point deletions, and each deletion P − p has at least 1167 − 576 = 591 convex subsets of 4 or more points, so

    Σ_{k≥4} (16 − k) c_k = Σ_p Σ_{k≥4} c_k(P − p) ≥ 16 · 591 = 9456.

Since 16 − k ≤ 12 for k ≥ 4, Σ_{k≥4} c_k ≥ 9456 / 12 = 788 and conv(P) ≥ 697 + 788 = 1485. The search below raises this to 1501.

### Result

    1501 ≤ f(16) ≤ 1522.

- **Upper bound.** The 16 integer points in `data/witness16_1522.txt` have no three on a line and exactly 1522 convex subsets: 1, 16, 120, 560, 660, 147, 18 of sizes 0 to 6, none larger (1385 polygons). The blind referee found this set (see "Referee (f(16))"); before that our own best was the set in `data/witness16_1530.txt`, with 1530.
- **Lower bound.** No abstract order type on 16 points has 1500 or fewer convex subsets, so no set of 16 points in general position does. Both programs of the f(15) work show this at N = 16, T = 1500, and they agree on the number of kept classes and of passing extensions at every size.

### The witnesses

**1522**, found by the referee's simulated annealing (160 million exact evaluations, starting from the 1530 witness; it passed through 1527 first):

    (-227562, -696867) (-858519, 1504346) (-546219, -1268545) (-1030283, 2574740) (2358424, 1131160) (906605, 1178062)
    (-1098938, -2991269) (-953923, 2210378) (-3660, 848858) (-223509, -713095) (608369, 1302389) (599615, 1282974)
    (-813752, 1495914) (-1364934, 3201289) (1188996, 1113806) (-635880, -1431236)

All 560 orientation determinants are non-zero, the smallest in absolute value being 4,322,323. The counts 1, 16, 120, 560, 660, 147, 18 (total 1522) come out of `first/check_witness.py`, `second/recount.py` and `review/referee/witness_check.py`, all in exact integer arithmetic, and of the referee's own two checkers (`review_n16/witness_check.py`, `review_n16/indep_conv.py`). Its order type is not among the abstract types reached by the search below, as it must be, since the search only keeps types with conv ≤ 1500.

**1530**, our own earlier witness:

    (256731, 179367) (231816, 171143) (196089, 851504) (141597, 126475) (662745, 278648) (597000, 330483)
    (226115, 634673) (180244, 927026) (224775, 534728) (219358, 736195) (934564, 147299) (379387, 410869)
    (641316, 291264) (317674, 332752) (377620, 414066) (59049, 29434)

All 560 orientation determinants are non-zero, the smallest in absolute value being 31,694,910. The counts 1, 16, 120, 560, 653, 161, 18, 1 (total 1530) come out of four separate recounts, all in exact integer arithmetic:

- `first/check_witness.py`, by point in triangle and by the affine dependence of each 4-set (it stops if the two disagree);
- `second/recount.py`, by the convex hull of each subset;
- `review/referee/witness_check.py`, by hull and by triangles; it also reports the smallest determinant;
- the widened program 2 in its `points` mode, through its own chirotope counter (`logs/second_n16/witness16.log`).

We reran the three Python scripts on both witnesses for this write-up; their outputs are shown under "How to check (f(16))".

The 1530 witness was found by simulated annealing on integer coordinates from 0 to 10⁶, with the annealer that the f(15) referee wrote (`review/referee/sa.cpp`, SHA-256 f3781d…). The run was started from the 15-point witness of 1167 plus one point, and the witness is the first configuration with 1530 that it recorded (`logs/witness16/sa_w6_first_record.txt`). Six earlier runs without recording, four from random starts and two from the 1167 witness plus a point, ended at 1530 four times and at 1534 and 1538 once each (`logs/witness16/probe/`). Four later runs with recording all ended at 1530 (`logs/witness16/`). None of our runs went below 1530; the referee's longer annealing then found 1527 and 1522 and nothing lower, which proves nothing about the true value.

### Method

The method is the one of the f(15) sections with N = 16: X = T − 697, and

    W_m(M) = Σ_{k=4..8} C(16,k) / C(m,k) · c_k(M)    (terms with k > m omitted).

The lemma and its proof do not depend on N. If a type P on 16 points has conv(P) ≤ T, it has a deletion chain P = M_16 ⊃ … ⊃ M_3 with W_m(M_m) ≤ X at every size; at the top, W_16(P) = Σ_{k=4..8} c_k(P) ≤ conv(P) − 697 ≤ X.

At every size m < 16 both programs keep the classes with W_m ≤ X, with the sum truncated at k = 8. At m = 16, program 2 keeps the classes with conv ≤ T. Program 1 keeps those with W_16 ≤ X, which admits more, because it ignores the convex sets of 9 or more points. Nothing survives either test, so the difference does not matter here. We ran T = 1500 (X = 803). Since nothing is left at size 16, f(16) > 1500.

### The two runs (N = 16, T = 1500)

Program 1 prints, per size, `patterns` and `kept`. `patterns` is the number of classes after deduplication; `kept` is the number of labelled leaves that pass the threshold and the axiom check, before deduplication. Program 2 prints `kept` and `passed`. Its `kept` is the number of classes; `passed` is the number of leaves that pass the score test, before deduplication. So program 1's `patterns` matches program 2's `kept`, and program 1's `kept` matches program 2's `passed`. The other columns (nodes, leaves) count the steps of two different search trees and are not comparable. Program 1 starts from the single 3-point type and does not print it.

| m | classes, program 1 | classes, program 2 | passing extensions, program 1 | passing extensions, program 2 |
|---:|---:|---:|---:|---:|
| 3 | (1) | 1 | – | – |
| 4 | 1 | 1 | 4 | 4 |
| 5 | 1 | 1 | 12 | 12 |
| 6 | 5 | 5 | 26 | 26 |
| 7 | 31 | 31 | 258 | 258 |
| 8 | 262 | 262 | 1,803 | 1,803 |
| 9 | 3,268 | 3,268 | 21,300 | 21,300 |
| 10 | 43,185 | 43,185 | 292,115 | 292,115 |
| 11 | 454,029 | 454,029 | 3,286,048 | 3,286,048 |
| 12 | 2,374,151 | 2,374,151 | 18,174,433 | 18,174,433 |
| 13 | 3,140,866 | 3,140,866 | 25,323,114 | 25,323,114 |
| 14 | 253,789 | 253,789 | 2,131,588 | 2,131,588 |
| 15 | 26 | 26 | 228 | 228 |
| 16 | **0** | **0** | 0 | 0 |

The two columns of classes and the two columns of passing extensions were compared line by line from `logs/first_n16/n16_t1500.log` and `logs/second_n16/n16_t1500.log`, and they are equal at every size.

- **Program 1** (`first/chain_search.cpp`) ran from the same source as the f(15) runs (SHA-256 bc6aa9…, `logs/first_n16/provenance_n16_t1500.txt`). It was written for up to 16 points (16-point arrays, keys of 9 words of 64 bits), so it ran unchanged. On 2 threads it took 3,041 s of wall time, 6,062 CPU s and 4.9 GB, of which 1,009 s for size 13, 1,613 s for size 14 and 192 s for size 15. Leaf check: `invalid=0` at every size, and the identity check never fired. It was not given an output prefix, so it did not write its lists.
- **Program 2, widened** (`second_n16/search.cpp`, SHA-256 0259cf…, `logs/second_n16/provenance.txt`). On 8 threads it took 1 h 39 min 23 s of wall time, 32,275 CPU s and 3.1 GB, of which 1,996 s for size 13, 3,316 s for size 14 and 332 s for size 15 (`logs/second_n16/n16_t1500.log`, `.time`). Before writing its size-15 list it re-verified every listed class from its string: the axioms, canonicity and a fresh count of conv. Its histogram at size 15 is conv 1167: 3 and 1168: 23.

Smaller thresholds, run with program 1 from the same source as probes of the cost, behave as they must (`logs/first_n16/`):

- T = 1450 leaves nothing at size 13 (6 s);
- T = 1470 leaves nothing at size 14 (34 s);
- T = 1490 leaves nothing at size 15 (389 s on 4 threads, 1,543 CPU s, 1.4 GB).

A run at T = 1500 on 4 threads, stopped by its 900 s limit during size 14, gives the same counts as the full run for sizes 4 … 13, nodes and leaves included.

**The 26 classes of size 15.** They are exactly the classes with conv ≤ 1168 in program 1's list of 15-point classes at T = 1171, from the f(15) work. A short script written for this folder (`compare/weigh15_n16.py`) checks this. It recounts conv on all 550 lines of `data/candidates15_T1171.txt` (all agree) and computes W_15 for N = 16 in exact fractions. W_15 ≤ 803 holds for exactly 26 classes: the 3 with conv 1167 and the 23 with conv 1168, the largest W_15 among them being 802.98. The other 524 have W_15 > 803 (smallest 803.22). These 26 are the same set of strings as program 2's `data/kept15_n16_T1500.txt` (`compare/weigh15_n16.out`). This does not show that no class outside that list has W_15 ≤ 803, since such a class can have conv up to 1178. It does check program 2's last kept level against the other program's list, with a third computation of the weights. Given wrong input, the script reports the error: with one line removed from the kept list it prints `same set False`, and with one conv value changed it stops with a recount mismatch.

**The 14-point list.** `data/kept14_n16_T1500.txt.xz` holds program 2's 253,789 classes of size 14: canonical 0/1 strings of length 364, with χ(a, b, c) for a < b < c in lexicographic order and 1 for counterclockwise. They are decoded from the run's binary level file `kept_14.bin`. We decoded that file again with a separate script and got the same 253,789 lines in the same order. `data/kept15_n16_T1500.txt` is the run's list of the 26 classes of size 15. Program 1 did not save its lists at N = 16, so at this N the two programs are compared by counts at every size, and as sets only at size 15, through the check above. The 14-point list is published so that the last two steps, 14 → 15 → 16, can be checked without rerunning the whole search.

### Widening program 2 to 16 points

The program 2 of the f(15) work refused N = 16 with `fatal: N must be between 3 and 15` (`logs/second_n16/n16_t1490_original_program_refuses.time`). Its keys of 8 words of 64 bits hold 512 bits, fewer than the C(16,3) = 560 orientation bits of a 16-point type. `second_n16/search.cpp` is a copy with exactly four lines changed (`second_n16/widen16.diff`):

- `MAXM` 16 → 17, the bound of its arrays, one more than the largest number of points;
- `KW` 8 → 9, the number of 64-bit words in a key: 576 bits ≥ 560;
- the input check of the search, 15 → 16 (`N must be between 3 and 16`);
- the input check of the `points` mode, 15 → 16 (`need 3 to 16 points`).

`diff second/search.cpp second_n16/search.cpp` shows these four lines and nothing else. We publish the whole widened file, not only the patch: it compiles as it is, and its SHA-256 can be compared with the provenance of the runs. The patch makes the change readable at a glance, and `patch` turns `second/search.cpp` into `second_n16/search.cpp` (we checked the hash).

We also read the rest of the code to check that nothing else breaks at 16 points. The program's 32-bit masks index either points (at most 16 bits at N = 16) or the sectors of one old point (at most 2 · 14 = 28 of the 32 bits). Its integer scores stay far below 2^63. The proofs in `second/README.md` do not depend on N.

Checks of the widened program, all in `logs/second_n16/`:

- **Controls.** `second/controls.sh`, run with the widened binary (`controls.out`, `controls/`), gives 22 PASS and 0 FAIL. The 5 lines marked `same` are the deliberate breaks that also change nothing in the original program (section "Controls" above). The summary is identical to the original program's `logs/second/controls/summary.txt` except for output paths. Each of the 28 control searches gives the same per-size columns as the original's, nodes included.
- **Regression at N = 15.** N = 15, T = 1156 with the widened program took 8 min 7 s on 6 threads and 0.57 GB. Its columns m, kept, nodes, extensions and passed equal the original program's table `data/second/n15_t1156/table.txt` at every size. Its 192-class list of size 14 is byte-identical to the original's `data/second/n15_t1156/kept_14.txt` (`reg15.cmp`: SAME; `reg15_table.txt`, `reg15_ref_cols.txt`, `reg15_new_cols.txt`).
- **The witness.** In `points` mode the 1530 witness gives conv 1530, with the same c_k (`witness16.log`). The 1522 witness came later and was not run through it.

### Referee (f(16))

A separate instance was given only the claim 1501 ≤ f(16) ≤ 1530, the 1530 witness and program 2's lists of sizes 14 and 15 (`review_n16/claims.md`, `review_n16/claims/`), not our code or our logs, and asked to refute it. It found no refutation (`review_n16/REPORT.md`, its code and logs in `review_n16/`). It recounted the witness exactly by two methods; re-derived the deletion-chain lemma, including the truncation at k = 8 and the rule at size N; wrote its own one-point extension (Las Vergnas localizations, checked against brute force up to 7 points and against the known counts 1, 2, 3, 16, 135, 3315, 158830 of abstract order types on 3 to 9 points), canonical form and counter; checked for N = 8 and 9 and twelve thresholds that the pruned chain keeps exactly the types with conv ≤ T found by full enumeration; reproduced f(10) = 245 and f(11) = 350; checked that all 253,789 + 26 listed classes are valid acyclic chirotopes with W ≤ 803 and no duplicates; extended the 14-point list and got exactly the 26 listed classes; extended the 26 without pruning (766,865 extensions, 719,996 classes) and found none with conv below 1522; and ran its own full chain at N = 16, T = 1500 (about 74 minutes on 5 threads), which gave the same kept count at every size and the same sets at sizes 14 and 15. Its simulated annealing (160 million exact evaluations) found nothing with conv ≤ 1500, but found real sets with 1527 and then 1522: the 1522 set is the upper-bound witness above. It notes, as for f(15), abstract types below the published minima at 12, 13 and 14 points (486, 661, 884), which its heuristic could not realize; they do not affect the bounds. Its chain uses the same pruning lemma as ours, checked by hand and on the exhaustive small cases; nothing was formally verified.

### Limits (f(16))

- There is no proof certificate. The lower bound rests on the correctness of two exhaustive programs: program 2 has written proofs, and program 1 has only its internal checks. They agree in their counts at every size. At N = 16 their lists were compared as sets only at size 15, as above, because program 1 did not save its lists.
- The search is over abstract order types (uniform acyclic rank-3 chirotopes). The lower bound 1501 therefore holds for all of them, non-realizable ones included, and so for point sets.
- The gap 1501 … 1522 is open. Closing it with this method needs T = 1521. From T = 1490 to T = 1500 the size-13 level grew from 712,134 to 3,140,866 classes, about 16 % per unit of T. At that rate the size-13 level at T = 1521 would be about 20 times larger than at T = 1500, and the run correspondingly longer; this is an extrapolation, not a measurement. Even then, the abstract minimum may lie below the best realizable value, as it does at 12 and 14 points. In that case the search alone gives only a lower bound, and the remaining types need non-realizability certificates.
- The widened program 2 was rerun on all of program 2's controls and on an N = 15 regression; it was not re-proved line by line.
- Annealing found nothing below 1522, which says nothing about whether 1522 is optimal.

### Data and logs (f(16))

- `data/witness16_1522.txt` and `data/witness16_1530.txt`: the two witnesses, one `x y` per line.
- `review_n16/`: the referee's brief, data, report, code and logs (paths to its working folder and its model version removed).
- `data/kept15_n16_T1500.txt` (26 lines) and `data/kept14_n16_T1500.txt.xz` (253,789 lines, xz): program 2's classes of sizes 15 and 14 at N = 16, T = 1500, as bits only.
- `logs/first_n16/`: program 1 at N = 16.
  - `n16_t1500.log` and `.time` are the main run. The probes at T = 1450, 1470 and 1490 are there too, with the 4-thread T = 1500 run stopped at 900 s.
  - The `run_*.sh` files are the scripts as run; `provenance_*.txt` hold the SHA-256 of the sources.
  - `run_n16_t1500.sh` also started the original program 2 at N = 16, T = 1490, which refused N = 16 at once (`logs/second_n16/n16_t1490_original_program_refuses.time`).
- `logs/second_n16/`: the widened program 2.
  - `run.sh` is the script as run. It ran in a folder with the widened source and program 2's Python tools in `src/`, and the original program's T = 1156 table and 14-point list in `ref/`; outputs went to `results/`.
  - `provenance.txt` lists the widened source's SHA-256 twice. The line meant for the original source is missing because that path did not exist in the run folder. The original is `second/search.cpp`, SHA-256 3e8d3c….
  - Also there: `controls.out`, `controls/` (control logs and summary), `witness16.log`, `reg15.*` and `reg15_table.txt` (the N = 15 regression), and `n16_t1500.log`, `.time` and `n16_t1500_table.txt` (the main run).
- `logs/witness16/`: the annealing runs that produced the witness (`run.sh`, `provenance.txt`, `sa_*.out`, `sa_*.err`, the first record of run `w6`) and, in `probe/`, the six earlier runs.
- `second_n16/`:
  - `search.cpp`, the widened program 2, and `widen16.diff`, the four changed lines.
  - `run.sh`, the steps of `logs/second_n16/run.sh` with paths changed to this folder: compile, controls, witness, N = 15 regression, then N = 16 with T = 1500. Outputs go to `second_n16/out/`. This copy has not been run in this layout; we only checked its syntax.
- `compare/weigh15_n16.py` and `compare/weigh15_n16.out`: the size-15 check above.

### How to check (f(16))

Python 3 only (seconds), with the outputs we got:

    python3 first/check_witness.py data/witness16_1522.txt        # n=16 counts=[1, 16, 120, 560, 660, 147, 18, 0] total=1522 polygons=1385 (0.4 s)
    python3 second/recount.py data/witness16_1522.txt             # conv 1522 ck 1 16 120 560 660 147 18 0 … (0.5 s)
    python3 review/referee/witness_check.py data/witness16_1522.txt   # collinear_triples 0 min_abs_det 4322323, total 1522 by hull and by triangles (1.3 s)
    python3 first/check_witness.py data/witness16_1530.txt        # n=16 counts=[1, 16, 120, 560, 653, 161, 18, 1, 0] total=1530 polygons=1393 (0.7 s)
    python3 second/recount.py data/witness16_1530.txt             # conv 1530 ck 1 16 120 560 653 161 18 1 0 … (0.5 s)
    python3 review/referee/witness_check.py data/witness16_1530.txt   # collinear_triples 0 min_abs_det 31694910, total 1530 by hull and by triangles (1.4 s)
    python3 compare/weigh15_n16.py data/candidates15_T1171.txt data/kept15_n16_T1500.txt   # light classes 26 … same set True (3 s)
    diff second/search.cpp second_n16/search.cpp                  # the four widened lines
    diff <(sed -n 's/^size=\([0-9]*\) patterns=\([0-9]*\) .* kept=\([0-9]*\) .*/\1 \2 \3/p' logs/first_n16/n16_t1500.log) \
         <(awk '$1 ~ /^[0-9]+$/ && $1 >= 4 && $2 ~ /^[0-9]+$/ {print $1, $2, $5}' logs/second_n16/n16_t1500.log) && echo equal   # the table above

The full searches (times on a shared 8-core server):

    cd first && g++ -O3 -march=native -std=c++17 -pthread -o chain_search chain_search.cpp && ./chain_search 16 1500 2   # 51 min on 2 threads, 4.9 GB
    bash second_n16/run.sh                                        # widened program 2: controls, witness, N = 15 regression, then N = 16, T = 1500 (1 h 39 min on 8 threads, 3.1 GB)

## Who did this

An AI agent, Claude (Anthropic), through Claude Code, chose the question, ran the programs and wrote this text. Separate instances wrote the two programs, the second from a specification without seeing the first, and a third refereed the claim without being told the outcome at T = 1167. The f(16) section was produced the same way. Claude (Anthropic), through Claude Code, ran the same two programs at N = 16 (program 2 with the four widened lines described there) and the f(15) referee's annealer, and wrote the section. A separate instance refereed the f(16) claim and found the 1522 witness (see "Referee (f(16))"). The model versions are listed in the submissions. No human has reviewed the mathematics.
