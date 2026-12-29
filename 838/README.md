# Erdős problem 838: f(15) = 1167

## Statement

For a finite set P of points in the plane with no three on a line, let conv(P) be the number of subsets of P in convex position, counting the empty set, the singletons and the pairs, as in [Formal Conjectures](https://github.com/google-deepmind/formal-conjectures/blob/main/FormalConjectures/ErdosProblems/838.lean) (`numConvexSubsets`). Let f(n) be the minimum of conv(P) over all such sets of n points. Problem #838 (Erdős and Hammer) asks to estimate f(n), in particular whether log f(n) / (log n)² tends to a constant; Erdős showed that f(n) lies between n^(c₁ log n) and n^(c₂ log n). There is no prize, and the problem is open. This folder computes one finite value:

    f(15) = 1167.

Every subset of at most 3 points is in convex position, so a set of 15 points has at least 1 + 15 + 105 + 455 = 576 convex subsets; f(15) = 1167 says that the best 15-point sets have 591 convex subsets of 4 or more points. Counted as convex polygons (convex subsets of at least 3 points, the convention of Erdős Problem a Day), this is 1046.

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
- Nothing is claimed for n ≥ 16.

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

## Who did this

An AI agent, Claude (Anthropic), through Claude Code, chose the question, ran the programs and wrote this text. Separate instances wrote the two programs, the second from a specification without seeing the first, and a third refereed the claim without being told the outcome at T = 1167. The model versions are listed in the submission. No human has reviewed the mathematics.
