# Second program: cube dissections by residue class (n = 4, 5, 6)

> Published copy. The final dissections of this program are in `../data/` (`n5/` and `n6.tar.xz`); the summaries, histories and verifier logs of `out/` are in `../logs/second/`.

Independent implementation of `../SPEC.md`. For n = 5 and n = 6 (and n = 4 as a sanity check) it builds, for every residue r mod M = 2^n − 1, an explicit dissection of an integer cube into integer cubes whose size is ≡ r (mod M), writes it in the SPEC format, and verifies every file with two verifiers written separately from the generators.

## Results

| n | M | stage | worst class W | c(n) ≤ W − M + 1 | published |
|---|---|---|---|---|---|
| 4 | 15 | guillotine DP | 733 (r = 13) | 719 | Prather 2019: worst 748, h(4) ≤ 733 |
| 4 | 15 | + pinwheel (final; refill finds nothing better) | **703** (r = 13) | **689** | |
| 5 | 31 | guillotine DP | 1921 (r = 30) | 1891 | 1891 (Hudelson 1998, Prather 2019) |
| 5 | 31 | + pinwheel | 1773 (r = 6) | 1743 | |
| 5 | 31 | + refill (final) | **1742** (r = 6) | **1712** | |
| 6 | 63 | guillotine DP | 215771 (r = 59) | 215709 | 246964 (Prather 2019) |
| 6 | 63 | + pinwheel | 192783 (r = 3) | 192721 | |
| 6 | 63 | + refill, 8 rounds (final) | **187841** (r = 38) | **187779** | |

Every file of every stage passes `check` (C++), and for n = 4 and n = 5 also `check.py`; the final n = 4 and n = 5 sets and the n = 5 DP set were re-checked with `check.py` on a second machine. The final dissections have grid side s ≤ 15 (n = 4), ≤ 18 (n = 5), ≤ 16 (n = 6). No class is improved further by substituting one dissection into a cube of another (checked on the final per-class sizes).

Checks against the literature: guillotine only reproduces n = 2 (worst 8, h(2) = 5) and n = 3 (worst 54, h(3) = 47, the per-class values of Prather's §4) exactly; for n = 5 it gives worst 1921 = Hudelson's bound, and 26 of Prather's 30 non-trivial class values in his Table 1 exactly. The other four: r = 19 (Prather 1383, guillotine 1414, pinwheel 1383), r = 0 and r = 6 (Prather's "T8−5" 1705 and "T8−6" 1742, DP 1767 and 1773, refill 1705 and 1742 exactly), and r = 14, whose table entry "T6−15, 1647" is not ≡ 14 (mod 31) and is a misprint (ours 603). **So for n = 5 the class that sets W = 1742 (r = 6) is Prather's published T8−6 value; what is new are the pinwheel classes r = 5, 11, 17, 23, 24, 30 that were Prather's worst (1803 … 1921).** For n = 4 Prather's Table 2 is matched or beaten in every class (2: 497 vs 542, 8: 653 vs 698, 12: 447 vs 552, 13: 703 vs 748).

### Per-class sizes

`final` is the size written in `out/n{n}/r{r}.txt` (bold = W), `s` its grid side, `DP` the guillotine + pinwheel DP value (`out/dp`), `guill.` the guillotine-only value (`out/guillotine`).

n = 4:

| r | final | s | DP | guill. | r | final | s | DP | guill. | r | final | s | DP | guill. |
|---|---|---|---|---|---|---|---|---|---|---|---|---|---|---|
| 0 | 435 | 15 | 435 | 435 | 5 | 320 | 5 | 320 | 320 | 10 | 370 | 5 | 370 | 370 |
| 1 | 1 | 1 | 1 | 1 | 6 | 66 | 3 | 66 | 66 | 11 | 131 | 6 | 131 | 131 |
| 2 | 497 | 12 | 497 | 602 | 7 | 502 | 9 | 502 | 517 | 12 | 447 | 12 | 447 | 552 |
| 3 | 693 | 10 | 693 | 723 | 8 | 653 | 12 | 653 | 728 | 13 | **703** | 12 | 703 | 733 |
| 4 | 499 | 10 | 499 | 499 | 9 | 534 | 10 | 534 | 534 | 14 | 584 | 15 | 584 | 584 |

n = 5:

| r | final | s | DP | guill. | r | final | s | DP | guill. | r | final | s | DP | guill. |
|---|---|---|---|---|---|---|---|---|---|---|---|---|---|---|
| 0 | 1705 | 8 | 1767 | 1767 | 11 | 1158 | 9 | 1158 | 1809 | 22 | 1541 | 6 | 1541 | 1541 |
| 1 | 1 | 1 | 1 | 1 | 12 | 1655 | 6 | 1655 | 1655 | 23 | 829 | 12 | 829 | 1573 |
| 2 | 901 | 6 | 901 | 901 | 13 | 1098 | 8 | 1098 | 1098 | 24 | 1605 | 12 | 1605 | 1915 |
| 3 | 1429 | 6 | 1429 | 1429 | 14 | 603 | 6 | 603 | 603 | 25 | 1420 | 8 | 1420 | 1420 |
| 4 | 1647 | 6 | 1647 | 1647 | 15 | 1131 | 6 | 1131 | 1131 | 26 | 212 | 3 | 212 | 212 |
| 5 | 1307 | 12 | 1307 | 1803 | 16 | 1659 | 6 | 1659 | 1659 | 27 | 1019 | 6 | 1019 | 1019 |
| 6 | **1742** | 8 | 1773 | 1773 | 17 | 947 | 9 | 947 | 1691 | 28 | 1547 | 6 | 1547 | 1547 |
| 7 | 782 | 4 | 782 | 782 | 18 | 1692 | 8 | 1692 | 1692 | 29 | 1393 | 6 | 1393 | 1393 |
| 8 | 721 | 6 | 721 | 721 | 19 | 1383 | 8 | 1383 | 1414 | 30 | 1456 | 18 | 1456 | 1921 |
| 9 | 1311 | 6 | 1311 | 1311 | 20 | 423 | 6 | 423 | 423 | | | | | |
| 10 | 1653 | 6 | 1653 | 1653 | 21 | 1137 | 6 | 1137 | 1137 | | | | | |

n = 6:

| r | final | s | DP | guill. | r | final | s | DP | guill. | r | final | s | DP | guill. |
|---|---|---|---|---|---|---|---|---|---|---|---|---|---|---|
| 0 | 50589 | 7 | 53550 | 56322 | 21 | 50925 | 7 | 54012 | 56658 | 42 | 50505 | 7 | 53466 | 55986 |
| 1 | 1 | 1 | 1 | 1 | 22 | 3487 | 6 | 3487 | 3487 | 43 | 1933 | 6 | 1933 | 1933 |
| 2 | 132806 | 16 | 132806 | 140933 | 23 | 135851 | 12 | 136040 | 139190 | 44 | 134360 | 12 | 134486 | 141353 |
| 3 | 187617 | 14 | 192783 | 214014 | 24 | 186945 | 14 | 192615 | 215547 | 45 | 187218 | 14 | 192447 | 213867 |
| 4 | 145723 | 14 | 151015 | 167458 | 25 | 144610 | 14 | 150658 | 168046 | 46 | 143497 | 14 | 150679 | 167878 |
| 5 | 127013 | 14 | 131423 | 144275 | 26 | 127664 | 14 | 131255 | 144107 | 47 | 127055 | 14 | 131339 | 144443 |
| 6 | 87135 | 14 | 91797 | 100806 | 27 | 87408 | 14 | 91629 | 101142 | 48 | 87870 | 14 | 91839 | 100974 |
| 7 | 50533 | 7 | 53494 | 55762 | 28 | 50995 | 7 | 53830 | 56602 | 49 | 50638 | 7 | 53788 | 56434 |
| 8 | 1331 | 6 | 1331 | 1331 | 29 | 3368 | 4 | 3368 | 3368 | 50 | 3011 | 6 | 3011 | 3011 |
| 9 | 133884 | 12 | 133884 | 142011 | 30 | 134094 | 16 | 134094 | 140457 | 51 | 135312 | 12 | 135564 | 138651 |
| 10 | 187687 | 14 | 192475 | 213328 | 31 | 187834 | 14 | 192559 | 214294 | 52 | 187603 | 14 | 192391 | 214945 |
| 11 | 143714 | 14 | 150770 | 167402 | 32 | 145121 | 14 | 150791 | 167234 | 53 | 144449 | 14 | 150434 | 168326 |
| 12 | 126579 | 14 | 131367 | 144219 | 33 | 127671 | 14 | 131199 | 144051 | 54 | 127314 | 14 | 131283 | 144387 |
| 13 | 87520 | 14 | 91867 | 100750 | 34 | 87037 | 14 | 91573 | 101086 | 55 | 87625 | 14 | 91783 | 100918 |
| 14 | 50477 | 7 | 53564 | 56210 | 35 | 50561 | 7 | 53522 | 56042 | 56 | 51086 | 7 | 54110 | 56882 |
| 15 | 2409 | 6 | 2409 | 2409 | 36 | 666 | 3 | 666 | 666 | 57 | 3963 | 6 | 3963 | 3963 |
| 16 | 134899 | 12 | 134962 | 139939 | 37 | 133219 | 12 | 133219 | 141535 | 58 | 134374 | 16 | 134374 | 139855 |
| 17 | 187127 | 14 | 192671 | 214469 | 38 | **187841** | 14 | 192503 | 212726 | 59 | 187610 | 14 | 192335 | 215771 |
| 18 | 144036 | 14 | 150903 | 168102 | 39 | 146199 | 14 | 150546 | 167682 | 60 | 144771 | 14 | 150567 | 166758 |
| 19 | 127090 | 14 | 131311 | 144163 | 40 | 126859 | 14 | 131143 | 143995 | 61 | 127888 | 14 | 131479 | 144331 |
| 20 | 87464 | 14 | 92063 | 100694 | 41 | 87611 | 14 | 91769 | 101030 | 62 | 87254 | 14 | 91727 | 100862 |

For n = 6 the classes group by r mod 7: a dissection of a cube of side s has size ≡ [7 ∤ s] + #{pieces whose side is a multiple of 7} (mod 7), because t^6 ≡ 1 (mod 7) when 7 ∤ t (similarly mod 9 with multiples of 3). The expensive classes need "holes": a cube of side 14 with 64 − h cubes of side 7 and h regions of volume 7^6 filled without multiples of 7. The class family r ≡ 3 (mod 7) needs h ≡ 5 and sets W.

## Method

### 1. Box DP (`dp.cpp`)

**State.** A box is a_1 × … × a_n with integer sides 1 ≤ a_i ≤ L, stored with sorted sides (a permutation of axes does not change which dissections exist). For each box B and residue r, `f_B[r]` is the least size found for a dissection of B with size ≡ r (mod M), or ∞. Boxes are ranked with the combinatorial number system (C(L+n−1, n) of them) and processed in increasing order of a_1 + … + a_n; every sub-box used by a pattern lies strictly inside B, so it has a smaller sum and its value is final. Boxes with equal sums run in parallel (OpenMP, 8 threads).

**Combining.** If B is the disjoint union of boxes B_1, …, B_m, dissections of the parts together form a dissection of B whose size is the sum, so f_B ≤ f_{B_1} ⊕ … ⊕ f_{B_m}, with ⊕ the min-plus convolution over Z_M.

**Patterns.** Each is a partition of B into boxes, hence gives a valid dissection.

1. *Cube*: if all sides are equal, B itself: f_B[1] ≤ 1.
2. *Guillotine*: for an axis j and 1 ≤ p ≤ a_j/2, B = {x_j < p} ∪ {x_j ≥ p}. (p > a_j/2 gives the same pair, and equal sides give the same children, so one axis per distinct side value suffices.)
3. *Pinwheel* (boxes with largest side ≤ P): two axes j, k with sides A, B', integers 0 < x_1 < x_2 < A, 0 < y_1 < y_2 < B'; with (x, y) the coordinates on axes j, k and the other coordinates over their full range, the five boxes are
   R_1 = [0, x_2) × [0, y_1), R_2 = [x_2, A) × [0, y_2), R_3 = [x_1, A) × [y_2, B'), R_4 = [0, x_1) × [y_1, B'), C = [x_1, x_2) × [y_1, y_2).
   Partition: if y < y_1 the point is in R_1 (x < x_2) or R_2 (x ≥ x_2); if y_1 ≤ y < y_2, in R_4 (x < x_1), C (x_1 ≤ x < x_2) or R_2 (x ≥ x_2); if y ≥ y_2, in R_4 (x < x_1) or R_3 (x ≥ x_1); the cases are exclusive. The mirror pinwheel is the image under x ↦ A − x, which maps the parameters to (A − x_2, A − x_1, y_1, y_2), so its sub-box shapes are already enumerated; the 180° rotation maps (x_1, x_2, y_1, y_2) to (A − x_2, A − x_1, B' − y_2, B' − y_1), so the DP enumerates only x_1 + x_2 ≤ A. The writer enumerates every parameter without these reductions.
4. *Cyclic corner* (boxes with largest side ≤ C): three axes with sides A, U, W, coordinates (x, u, w), 0 < p < A, 0 < q < U, 0 < t < W:
   K = [0,p) × [0,q) × [0,t), P_1 = [p,A) × [0,q) × [0,W), P_2 = [0,A) × [q,U) × [0,t), P_3 = [0,p) × [0,U) × [t,W), K' = [p,A) × [q,U) × [t,W).
   Partition: x ≥ p, u < q → P_1; x ≥ p, u ≥ q → P_2 (w < t) or K' (w ≥ t); x < p, u < q → K (w < t) or P_3 (w ≥ t); x < p, u ≥ q → P_2 (w < t) or P_3 (w ≥ t); P_1, P_2, P_3 are pairwise separated by u, x and w respectively. Both chiralities are enumerated.

A "cube in a corner with the rest cut into boxes" needs no separate pattern: the complement of a corner box is a staircase of n boxes, i.e. a sequence of guillotine cuts; the cyclic corner is its smallest non-guillotine variant in three axes.

**Exact pruning.** For a five-box pattern the sum of the five minima min_r f_{B_i}[r] bounds every residue of the combination from below; if it is at least max_r f_B[r] the pattern is skipped. Results are identical with and without it.

**Substitution closure.** Replacing a cube of side u by a dissection of a cube of side t with k pieces, after scaling the grid by t / gcd(u, t), adds k − 1 pieces. Dijkstra over Z_M on the increments D[r] − 1 (D = best single-cube size per class) gives the least size reachable this way; the writer performs the substitutions explicitly. In all final runs the direct dissections were already best (the path is exercised and verified with small L, e.g. `./dp 4 5 dir --pinwheel 5`, which writes grids of side 25).

**Writer.** For a box, residue and value v it enumerates the same options (all axes, positions, pattern parameters) and takes the first whose children combine to exactly v, back-tracking residues through prefix convolutions; choices are memoised per (box, residue); coordinates are mapped from sorted to actual axes through the sorting permutation of each child. The written size is compared with the DP value and the program aborts on a mismatch.

### 2. Refill local search (`refill.cpp`, driven by `improve.py`)

Input: a verified dissection. For each chosen subset X (possibly empty) of its cubes of side `removeSide` (3 here; all subsets of size ≤ k when there are few, otherwise a random sample):

1. keep every cube of side ≥ 3 that is not in X (cubes of side 1 and 2 are discarded);
2. for t from the largest side present down to `removeSide` + 1, place a cube of side t at every position whose coordinates are multiples of t and whose t^n cells are all free;
3. scan the cells in a random axis order with random reflections; at each still-free cell place a cube of side 2 extending forward in the scan orientation if all its cells are free and inside, and a unit cube otherwise.

Every placed cube occupies only free cells inside [0, s)^n and the scan reaches every cell, so the result is a dissection (and the verifiers check it anyway). The best result per residue is kept. `improve.py` starts from the DP output, runs refill on the current best file of every class (grid side ≤ 16, size ≥ 200; 8 processes), keeps any class that got smaller, and repeats for several rounds (resumable through `round.txt`; `history.txt` logs each round).

Starting from the DP's class-18 dissection for n = 5 (eight 3-cubes in the box [4,8) × [0,4) × [0,8)^3 of an 8-cube, 24 four-cubes), removing three resp. two of the eight 3-cubes and refilling gives exactly Prather's T8−5 (1705 = 27 four-cubes, 5 three-cubes, 72 two-cubes, 1601 units) and T8−6 (1742 = 26, 6, 96, 1614). For n = 6 the refill improves 49 of the 63 classes (the side-7 "hole" fillings: the best 7-cube dissection goes from 53466 to 50477 pieces); rounds: 188597, 188212, 188212, 188023, 187897, 187841, 187841, 187841 (8 rounds, 2 improvements in the last one).

## Verifiers

`check.cpp`: `./check <dir> <n>` (whole output directory) or `./check --file <path> <n> <r>`. From the files alone it checks: the summary lists each residue 0 … M − 1 once; the header `n s size` matches the summary; size ≡ r (mod M); exactly `size` cube lines of n + 1 integers; every side ≥ 1 and every cube inside [0, s)^n; Σ t^n = s^n exactly (128-bit, overflow-guarded). Disjointness by recursive splitting: for a region R and the cubes meeting it, at most one cube means no overlap in R; otherwise R is shrunk to the bounding box of the clipped cubes and split at a cube boundary strictly inside it (median boundary on the axis whose split keeps the larger half smallest), each cube going to every half it meets; if no boundary lies strictly inside, all cubes cover the whole region, so two or more overlap. A pair overlapping in R overlaps in one half and is passed to it, so the test is exact. Disjoint + inside + total volume s^n ⇒ tiling. The 63 final n = 6 files (≈ 190 000 cubes each) take about 17 s.

`check.py`: same header, residue, containment and volume checks; disjointness by a sweep (sorted by first coordinate, all pairs whose first-axis intervals meet compared on the other axes); and, when s^n ≤ cell_limit (300 000 in `run.sh`), every unit cell painted and required to be covered exactly once. Used for n ≤ 5.

**Controls** (`controls.py`, on the largest final class of each dimension): the unchanged file passes; a cube shifted by one, a cube removed (header adjusted / header kept), a wrong claimed residue, a duplicated cube, a cube pushed outside, and a cube moved onto another cube of the same side all fail, in both verifiers, each for the intended reason (overlap; volume; line count; residue; volume; containment; overlap). Log: `out/controls/controls.log` (24 verdicts, all as expected).

## Cost

Final `run.sh` from scratch, 8 threads (wall time / peak memory): guillotine DPs 2.7 s, 2.3 s, 15 s (328 MB); pinwheel DPs 4.4 s, 33 s, 52 s (327 MB); refill n = 4: 5 s, n = 5: 70 s, n = 6: 824 s; verification and controls about 2 minutes. Total about 20 minutes. The exploration before (parameter sweeps below) used roughly another 40 minutes of 8-thread time.

| n | DP run | W | time |
|---|---|---|---|
| 4 | guillotine, L = 10 / 12 … 30 | 778 / 733 | ≤ 2 s |
| 4 | L = P = 12, no cyclic / cyclic only C = 12 | 703 / 733 | < 1 s |
| 4 | L = P = C = 16 / 20 / 24 | 703 | 5 / 25 / 76 s |
| 5 | guillotine, L = 12 … 36 | 1921 | ≤ 9 s |
| 5 | L = P = 12 / cyclic only C = 12 | 1773 / 1921 | 3 s |
| 5 | L = P = C = 16; L = P = 20 | 1773 | 34 s; 58 s |
| 6 | guillotine, L = 14 / 16 / 21 / 24 / 28 … 42 | 217563 / 216149 / 216023 / 216023 / 215771 | 9 s … 191 s (L = 42: 10.7 M boxes, 2.9 GB) |
| 6 | L = 28, P = 10 / 12 / 14 / 16 | 196213 / 196213 / 192783 / 192783 | 22 / 33 / 58 / 135 s |
| 6 | L = 28, P = 14, C = 8 / 10 / 14 | 192783 | 68 / 64 / 162 s |
| 6 | L = 35, P = 14 | 192783 | 114 s |

## Observations and open leads

- The cyclic corner pattern never improved anything; larger L or P did not improve the DP either. The refill (a greedy repacking) beats the DP inside the 7-holes for n = 6, so the DP's hole fillings are far from optimal.
- Lower bound for a side-7 hole in dimension 6: every axis-parallel line meets a piece of odd side; at most 6^5 lines per direction can meet exactly one 3-cube and otherwise even pieces, so without 5-cubes at least 7^5 − 6^5 = 9031 lines per direction contain a unit cube. The best 7-cube found has 50477 pieces, almost all units, so better hole fillings could lower c(6) a lot.
- The n = 6 refill was still improving slowly at the end (2 classes in round 8, W unchanged for the last three rounds); more rounds or more tries per round would likely shave a little more.

## Files

- `dp.cpp` — box DP, closure and writer. `./dp n L outDir [--pinwheel P] [--cyclic C] [--threads T]` writes `r{r}.txt`, `summary.txt` (`r size s`), `direct.txt` (best single-cube size per class with its side, and the least non-trivial size of each cube), `plan.txt` (substitution steps), `patterns.txt` (non-guillotine patterns used in the worst class).
- `refill.cpp` — `./refill in.txt removeSide maxRemove subsetBudget tries seed outDir tag`; `improve.py` — rounds of refill over all classes.
- `check.cpp`, `check.py` — verifiers; `controls.py` — corrupted copies for the controls.
- `run.sh` — builds, runs `out/guillotine/n{4,5,6}`, `out/dp/n{4,5,6}`, the refill rounds into `out/n{4,5,6}` (the final answer), both verifiers and the controls; resumable (directories with a `verified` marker are skipped, refill resumes at the last finished round); exits non-zero on any failure. Run it with `taskset -c 0-7 nice -n 10 ./run.sh`.
- `out/` — summaries, logs, histories and costs of every stage, and the n = 4 and n = 5 dissection files. The n = 6 dissection files (63 files of 2–4 MB per stage) are not copied here; `run.sh` regenerates them in about 20 minutes.
