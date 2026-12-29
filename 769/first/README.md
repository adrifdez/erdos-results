# Cube dissections by residue class (program 1)

> Published copy. The final dissections of this program are not included (they are superseded by the second program's, in `../data/`); `run.sh` regenerates them in a few minutes. Its logs are in `../logs/first/`. "The scout" below is an earlier exploratory prototype of ours, a single program whose per-class minima are in `scout_minima_*.txt`.

For a dimension n let M = 2^n − 1. A dissection of the cube [0, s)^n is a set of axis-parallel cubes with integer corners and integer sides that are pairwise disjoint and whose union is the cube. Splitting one cube of a dissection into 2^n cubes of half the side (after doubling the grid) adds M cubes. So if for every residue r mod M there is a dissection with k_r ≡ r (mod M) cubes, then every k ≥ W − M + 1, with W = max_r k_r, is the number of cubes of some dissection of the unit cube, and c(n) ≤ W − M + 1.

This folder builds one explicit dissection per residue class for n = 5 and n = 6, writes it in the format of `../SPEC.md`, and checks it with three verifiers that read only those files.

## Results

| n | search (max side, pinwheels up to side, proportional sharing) | worst class | W | bound |
|---|---|---|---|---|
| 5 | 16, 16, yes | 6 | 1773 | c(5) ≤ 1743 |
| 6 | 16, 16, yes | 3 | 192783 | c(6) ≤ 192721 |

Per class: the size of the dissection in `out/n{n}/r{r}.txt`, the side s of its grid, and the scout's minimum for the same class (pinwheels up to side 9 in dimension 5, guillotine cuts only up to side 16 in dimension 6, and only cubes share dissections). All three verifiers accept all 31 + 63 files, `cellgrid.py` included (the finest grid is 24^6 cells). In dimension 6 the classes ≡ 3 (mod 7) are the hard ones: a count k of a dissection of the q-cube satisfies k ≡ q^6 + (number of cubes whose side is a multiple of 7) (mod 7), because t^6 ≡ 1 (mod 7) when 7 does not divide t.

### n = 5 (M = 31)

| r | size | s | scout (pinwheels ≤ 9, cubes share) |
|---|---|---|---|
| 0 | 1364 | 24 | 1767 |
| 1 | 1 | 1 | 1 |
| 2 | 901 | 6 | 901 |
| 3 | 1429 | 6 | 1429 |
| 4 | 1647 | 6 | 1647 |
| 5 | 1307 | 12 | 1338 |
| 6 | 1773 | 8 | 1773 |
| 7 | 782 | 4 | 782 |
| 8 | 721 | 6 | 721 |
| 9 | 1311 | 6 | 1311 |
| 10 | 1653 | 6 | 1653 |
| 11 | 1158 | 18 | 1158 |
| 12 | 1655 | 6 | 1655 |
| 13 | 1098 | 8 | 1098 |
| 14 | 603 | 6 | 603 |
| 15 | 1131 | 6 | 1131 |
| 16 | 1659 | 6 | 1659 |
| 17 | 947 | 9 | 947 |
| 18 | 1692 | 8 | 1692 |
| 19 | 1383 | 8 | 1383 |
| 20 | 423 | 6 | 423 |
| 21 | 1137 | 6 | 1137 |
| 22 | 1541 | 6 | 1541 |
| 23 | 829 | 12 | 1573 |
| 24 | 1605 | 12 | 1636 |
| 25 | 1420 | 8 | 1420 |
| 26 | 212 | 3 | 212 |
| 27 | 1019 | 6 | 1019 |
| 28 | 1547 | 6 | 1547 |
| 29 | 1393 | 6 | 1393 |
| 30 | 1456 | 18 | 1518 |

### n = 6 (M = 63)

| r | size | s | scout (guillotine ≤ 16, cubes share) |
|---|---|---|---|
| 0 | 53550 | 7 | 56322 |
| 1 | 1 | 1 | 1 |
| 2 | 132806 | 16 | 140996 |
| 3 | 192783 | 14 | 214014 |
| 4 | 151015 | 14 | 167458 |
| 5 | 131423 | 14 | 144275 |
| 6 | 91797 | 14 | 100806 |
| 7 | 53494 | 7 | 55762 |
| 8 | 1331 | 6 | 1331 |
| 9 | 133884 | 24 | 142074 |
| 10 | 192475 | 14 | 213391 |
| 11 | 150770 | 14 | 167402 |
| 12 | 131367 | 14 | 144219 |
| 13 | 91867 | 14 | 100750 |
| 14 | 53690 | 7 | 56210 |
| 15 | 2409 | 6 | 2409 |
| 16 | 134962 | 24 | 139939 |
| 17 | 192671 | 14 | 214595 |
| 18 | 150903 | 14 | 168102 |
| 19 | 131311 | 14 | 144163 |
| 20 | 92063 | 14 | 100694 |
| 21 | 54138 | 7 | 56658 |
| 22 | 3487 | 6 | 3487 |
| 23 | 135536 | 16 | 139190 |
| 24 | 192615 | 14 | 215673 |
| 25 | 150658 | 14 | 168046 |
| 26 | 131255 | 14 | 144107 |
| 27 | 91629 | 14 | 101142 |
| 28 | 53830 | 7 | 56602 |
| 29 | 3368 | 4 | 3368 |
| 30 | 134031 | 16 | 140457 |
| 31 | 192559 | 14 | 214294 |
| 32 | 150791 | 14 | 167234 |
| 33 | 131199 | 14 | 144051 |
| 34 | 91573 | 14 | 101086 |
| 35 | 53522 | 7 | 56042 |
| 36 | 666 | 3 | 666 |
| 37 | 133219 | 12 | 141535 |
| 38 | 192503 | 14 | 212726 |
| 39 | 150546 | 14 | 167682 |
| 40 | 131143 | 14 | 143995 |
| 41 | 91769 | 14 | 101030 |
| 42 | 53466 | 7 | 55986 |
| 43 | 1933 | 6 | 1933 |
| 44 | 134486 | 24 | 141353 |
| 45 | 192447 | 14 | 213993 |
| 46 | 150679 | 14 | 167878 |
| 47 | 131339 | 14 | 144443 |
| 48 | 91839 | 14 | 100974 |
| 49 | 53914 | 7 | 56434 |
| 50 | 3011 | 6 | 3011 |
| 51 | 135564 | 24 | 138651 |
| 52 | 192391 | 14 | 215071 |
| 53 | 150434 | 14 | 168326 |
| 54 | 131283 | 14 | 144387 |
| 55 | 91783 | 14 | 100918 |
| 56 | 54110 | 7 | 56882 |
| 57 | 3963 | 6 | 3963 |
| 58 | 134374 | 16 | 139855 |
| 59 | 192335 | 14 | 216149 |
| 60 | 150567 | 14 | 166758 |
| 61 | 131479 | 14 | 144331 |
| 62 | 91727 | 14 | 100862 |


## Files

- `dissect.c`: the search and the writer of the dissections. `dissect N Q P S DIR [SEED]` searches all boxes with sides ≤ Q, tries pinwheels in boxes whose largest side is ≤ P (0 turns them off), lets proportional boxes share dissections if S = 1 (only cubes if S = 0), and writes `DIR/r{r}.txt` and `DIR/summary.txt`. It saves its progress after every pass in `DIR/state.bin` and resumes from it. SEED is the `state.bin` of a finished search that is contained in this one (same n and S, smaller or equal Q and P); it only shortens the iteration.
- `verify.c`: fast verifier, recursive splitting (below). `verify N DIR` checks a whole directory; `verify file PATH R` checks one file stated to be in class R.
- `cells.c`: second verifier, cell by cell on a bitmap of s^n bits. Same command line.
- `cellgrid.py`: third verifier, cell by cell in Python, a rewrite of the scout's `rebuildgrid.py` that reads the output files instead of the search table. `python3 cellgrid.py N DIR [MAX_CELLS]`.
- `controls.py`, `controls.sh`: controls that must fail (and one that must pass), printing PASS/FAIL per control.
- `reproduce.sh`: regenerates and verifies the tables built with the scout's rules and the published checks (below); `scout_minima_n5_q9_p9.txt` and `scout_minima_n6_q16_p0.txt` hold the scout's class minima (`r size`) to compare with.
- `run.sh`: compiles, regenerates everything from scratch (resumable, at most 8 threads), runs the three verifiers on every class, runs the controls, packs `out/n5.tar.xz` and `out/n6.tar.xz`, unpacks them and verifies the unpacked copy again. It exits with a non-zero status if anything fails.
- `out/n5`: the dissections of dimension 5, `summary.txt` (lines `r size s`) and `parameters.txt`; `out/n5.tar.xz` and `out/n6.tar.xz`: both directories packed. The 63 files of dimension 6 take 106 MB expanded and are kept only in the archive (`tar -xJf out/n6.tar.xz -C out`, then `bin/verify 6 out/n6`).
- `logs/`: the logs of the run.

## The construction

The search works on integer boxes B = d_1 × … × d_n with 1 ≤ d_i ≤ Q, up to a permutation of the axes (it keeps the sides sorted). For each box and each residue r it computes T[B][r], the least number of cubes, ≡ r (mod M), of a dissection of B that it can build from the following four rules. Every rule turns dissections of smaller pieces into a dissection of B, so every finite value of the table belongs to a real dissection, which the writer then builds explicitly.

1. **Unit.** The box 1^n is one cube: T = 1 in class 1.
2. **Guillotine cut.** For an axis a and 1 ≤ p < d_a, B is the disjoint union of B_1 = {x ∈ B : x_a < p} and B_2 = {x ∈ B : x_a ≥ p}, boxes with side p and d_a − p along a. A dissection of B_1 and one of B_2 (moved by p along a) are a dissection of B, with k_1 + k_2 cubes, in class r_1 + r_2.
3. **Pinwheel.** For two axes a ≠ b, with W = d_a, H = d_b, and integers 1 ≤ x_1 < x_2 < W, 1 ≤ y_1 < y_2 < H, the five boxes that span B in every other axis and have these projections on the (a, b) plane:

       A = [0, x_2) × [0, y_1)      B = [x_2, W) × [0, y_2)      C = [x_1, W) × [y_2, H)
       D = [0, x_1) × [y_1, H)      E = [x_1, x_2) × [y_1, y_2)

   partition B. They are pairwise disjoint: A and B are separated by x = x_2, A and C by y (y_1 < y_2), A and D by y = y_1, A and E by y = y_1, B and C by y = y_2, B and D by x (x_1 < x_2), B and E by x = x_2, C and D by x = x_1, C and E by y = y_2, D and E by x = x_1. Their areas add up to WH:
   x_2 y_1 + (W − x_2) y_2 + (W − x_1)(H − y_2) + x_1 (H − y_1) + (x_2 − x_1)(y_2 − y_1) = WH (expand: every other term cancels). Disjoint pieces inside B with total volume vol(B) cover B. Dissections of the five pieces give a dissection of B with k_A + … + k_E cubes. None of the five pieces is empty, and no cut along a or b separates them, so this is not a guillotine step.
4. **Proportional boxes share dissections.** If B = g·P and B' = m·P for a box P and integers g, m, then scaling a dissection of B' by g/m gives a dissection of B with the same number of cubes, on a grid refined by m/gcd(g, m). So every box can take the best value of every box with the same shape (sides proportional) in the search range. With S = 0 only cubes do this (every cube can take the best dissection of any cube); this is the scout's rule, and it is what puts a whole dissection of the q-cube into a sub-cube of side t (for example class 10 of the scout's 6D table, a 16-cube scaled into a cube of side 3 inside a cube of side 16, on a grid of side 48). With S = 1 every shape does it.

Rule 4 links boxes in both directions (big to small and small to big), so the table is computed by passes: within a pass the boxes are processed by increasing d_1 + … + d_n (every piece of rules 2 and 3 has a smaller sum, so its value is already final for the pass), and the shared value of each shape is updated as soon as one of its boxes is done. The passes repeat until a whole pass changes no shared value. Values only decrease and are positive integers, so this stops; in the last pass every box was computed from the final shared values, so the stored table is consistent. The values do not depend on the seed: each is the least count over all finite constructions in the family.

The class arithmetic is a cyclic min-plus product: for two pieces with tables u and v, the combined table is w[r] = min over i of u[i] + v[(r − i) mod M]. The search does it with vector instructions on rows padded to 32 (n = 5) or 64 (n = 6) entries.

Shortcuts that do not change the result:
- Axes with equal sides are tried once (the box is symmetric).
- A pinwheel and its rotation by 180 degrees, (x_1, x_2, y_1, y_2) → (W − x_2, W − x_1, H − y_2, H − y_1), have the same five piece shapes, so only x_1 + x_2 ≤ W (and y_1 + y_2 ≤ H when x_1 + x_2 = W) are tried. The mirror images and the transposed pinwheel also have the same piece shapes, so one orientation and one pair a < b suffice.
- For fixed (x_1, x_2), the products A·D (which depend on y_1) and B·C (which depend on y_2) are computed once; for a fixed gap y_2 − y_1 (which fixes E) the minimum over y_1 of (A·D)·(B·C) is taken before multiplying by E, since min distributes over +.

For each box and class the search stores only the rule and its parameters (axis and p, or the axes, x_1, x_2 and y_2 − y_1). The writer rebuilds the dissection top-down from the smallest cube that attains the class: for a cut or a pinwheel it searches the classes (and y_1) of the pieces whose values add up exactly to the stored value, and for rule 4 it picks the box of the same shape that attains the value without using rule 4 itself (this ends, because the values of the pieces are strictly smaller). It tracks the unit length of every piece as an exact fraction; the grid side s of the file is the side of the top cube times the least common multiple of all denominators, so every corner and side is an integer. It checks that it emitted exactly the stored number of cubes.

## The verifiers

All three read only `summary.txt` and the files `r{r}.txt`, and check: one summary line per class r = 0 … M − 1 and no other; the file header `n s size` equal to the summary line; exactly `size` cube lines of n + 1 integers; size ≡ r (mod M); every cube has side ≥ 1 and lies in [0, s)^n; the volumes add up to s^n (exact 128-bit arithmetic).

- `verify.c` then proves that no two cubes overlap by recursive splitting. A region R (initially the whole cube) with the list L of cubes that meet it in positive volume: if L is empty, fail; if the clipped volumes of L do not add up to vol(R), fail; if L has one cube, it covers R. Otherwise it picks, among the faces of the cubes of L that cross the interior of R, a plane x_a = c that cuts the fewest cubes of L, and among those the most balanced one, splits R in two and recurses with the cubes that meet each half. If no face crosses the interior, every cube of L contains R and there are at least two, so they overlap: fail. When it succeeds, the leaves partition the big cube and each leaf meets exactly one cube, which covers it. Two overlapping cubes would meet some leaf in positive volume together, so there is no overlap, and every point is covered. In these dissections almost every split is a guillotine plane, so the work is close to linear (a class with 193 000 cubes in dimension 6 takes about 1.5 s).
- `cells.c` marks every unit cell [x, x + 1)^n of the grid in a bitmap of s^n bits, failing if a cell is marked twice, and then counts the marked cells. It handles grids up to about 3·10^10 cells.
- `cellgrid.py` does the same with a byte array in Python, for grids up to `MAX_CELLS` cells (default 2^26; `run.sh` uses 3·10^8).

## Controls

`controls.sh` takes the worst class of each dimension (and in dimension 6 also the class with the finest grid) and checks that every verifier rejects: a guillotine cut shifted by one unit (all cubes beyond a plane that no cube crosses moved back by one: overlap and a gap, same volume), one cube shifted by one unit, one cube moved onto another of the same side, the last cube line deleted with the header unchanged, the last M cube lines deleted with header and summary adjusted (the residue still agrees, only the volume is wrong), a cube moved outside, M copies of a cube added, a file stated as the next class (wrong residue), and a class missing from the summary. The untouched files must be accepted.

Output of the last run (`logs/controls.log`, paths shortened):

```
PASS untouched dissections (n=5 class 6) are accepted (verify, cells, cellgrid)
PASS cut shifted by one unit (n=5 class 6) is rejected as an overlap (all three: overlap)
PASS one cube shifted by one unit (n=5 class 6) is rejected as an overlap (all three: overlap)
PASS one cube moved onto another of the same side (n=5 class 6) is rejected as an overlap (all three: overlap)
PASS last cube line deleted, header unchanged (n=5 class 6) is rejected for its size (all three: size)
PASS last 2^n-1 cubes deleted, header and summary adjusted so the residue still agrees (n=5 class 6) is rejected for its volume (all three: volume)
PASS cube moved outside (n=5 class 6) is rejected (all three: outside)
PASS 2^n-1 copies of a cube added, header and summary adjusted (n=5 class 6) is rejected (verify and cellgrid: volume; cells: overlap, found while marking)
PASS file stated as class 7 (n=5 class 6) is rejected for its residue (all three: residue)
PASS class 6 missing from the summary (n=5 class 6) is rejected (all three: missing class 6)
PASS untouched file (n=6 class 3) is accepted (verify, cells, cellgrid)
PASS cut shifted by one unit (n=6 class 3) is rejected as an overlap (all three)
PASS one cube moved onto another of the same side (n=6 class 3) is rejected as an overlap (all three)
PASS last 2^n-1 cubes deleted with the header adjusted (n=6 class 3) is rejected for its volume (all three)
PASS cube moved outside (n=6 class 3) is rejected (all three)
PASS file stated as class 4 (n=6 class 3) is rejected for its residue (all three)
PASS untouched file (n=6 class 9, grid 24) is accepted (verify, cells)
PASS cut shifted by one unit (n=6 class 9) is rejected as an overlap (verify, cells)
PASS one cube moved onto another of the same side (n=6 class 9) is rejected as an overlap (verify, cells)
PASS last 2^n-1 cubes deleted with the header adjusted (n=6 class 9) is rejected for its volume (verify, cells)
PASS cube moved outside (n=6 class 9) is rejected (verify, cells)
PASS file stated as class 10 (n=6 class 9) is rejected for its residue (verify, cells)
controls: all PASS
```

## Reproduction of the scout's values

With the scout's rules (S = 0) the program gives, class by class, the same minima as the scout's prototype: n = 5 with pinwheels up to side 9, worst class 6 with 1773 (c(5) ≤ 1743); n = 6, guillotine only up to side 16, worst class 59 with 216149 (c(6) ≤ 216087), including classes 10 (grid 48) and 58 (grid 36), which `verify` and `cells` accept (`cellgrid.py` skips these two grids, too large for Python). It also reproduces the published values used as checks: n = 4 guillotine only, worst 733 (c(4) ≤ 719, Prather); n = 4 with pinwheels, worst 703 (c(4) ≤ 689, Josepho); n = 5 guillotine only up to side 9 and with pinwheels up to side 8, worst 1921 (c(5) ≤ 1891, Hudelson and Prather).

`reproduce.sh` (called by `run.sh`) regenerates these six tables under `repro/`, checks the worst class of each and compares the full class tables of n = 5 (pinwheels ≤ 9) and n = 6 (guillotine ≤ 16) with the scout's (`scout_minima_*.txt`, copied from the scout's dumps), and runs the three verifiers on all of them. `cellgrid.py` skips the two fine grids (36^6 and 48^6 cells are too many for Python); `verify` and `cells` accept them.

## The improvement searches

All runs used 8 threads pinned to cores 0–7 at nice 10, on cores shared with other jobs (load 20 to 29 on 32 cores), so the wall times are pessimistic: the user time was only about twice the wall time.

| n | max side Q | pinwheels up to | sharing | worst class | W | bound | wall time | passes | memory |
|---|---|---|---|---|---|---|---|---|---|
| 5 | 9 | 9 | cubes | 6 | 1773 | 1743 | 1.7 s | 2 | 3 MB |
| 5 | 10, 11, 12, 13, 14 | = Q | cubes | 6 | 1773 | 1743 | 2.0, 2.1, 4.4, 4.9, 6.6 s | 2 | ≤ 6 MB |
| 5 | 14 | 14 | proportional | 6 | 1773 | 1743 | 11.7 s | 4 | not measured |
| 5 | 16 | 16 | proportional | 6 | 1773 | 1743 | 23 s | 4 | 11 MB |
| 5 | 18 | 18 | proportional | 6 | 1773 | 1743 | 47 s | 4 | 17 MB |
| 5 | 20 | 20 | proportional | 6 | 1773 | 1743 | 143 s | 4 | 27 MB |
| 6 | 16 | none | cubes | 59 | 216149 | 216087 | 11 s | 2 | 64 MB |
| 6 | 16 | none | proportional | 59 | 215834 | 215772 | 16 s | 4 | 77 MB |
| 6 | 16 | 16 | proportional | 3 | 192783 | 192721 | 223 s | 4 | 76 MB |
| 6 | 18 | 18 | proportional, seeded from Q = 16 | 3 | 192783 | 192721 | 529 s | 3 | 128 MB |
| 6 | 20 | 20 | proportional, seeded from Q = 18 | 3 | 192783 | 192721 | 1222 s | 3 | 214 MB |

- n = 5: pinwheels up to side 20 do not lower the worst class 6 (1773, an 8-cube with 25 cubes of side 4, 6 of side 3, 128 of side 2 and 1614 of side 1). They lower other classes: with Q = 14 classes 5, 23, 24 and 30 (30: 1518 → 1487, and 1456 with proportional sharing), and from Q = 16 on class 0 (1767 → 1364, grid 24). Q = 16, 18 and 20 give the same table, class by class. Seen as a numerical semigroup (j = k − 1 is closed under addition, since a cube can be replaced by a dissection), 28 of the 30 nonzero class minima of j are not the sum of the minima of two other classes; the worst one (j = 1772, class 5) is one of them. Larger searches of this kind did not lower it, so lowering it probably needs a new kind of construction.
- n = 6: pinwheels lower the worst class from 216149 to 192783 (−10.8 %). Q = 18 and Q = 20 give exactly the same 63 class minima as Q = 16.
- The scout estimated 30 to 60 minutes on one thread for n = 5 with pinwheels up to side 14; this program does it (4 passes, 8 shared threads) in 12 s, because of the vector min-plus product, the 180-degree symmetry and the sharing of the products A·D and B·C over the pinwheel parameters.

## Measured costs

Last full run (`run.sh` from an empty folder; final searches n = 5 and n = 6 with Q = P = 16 and proportional sharing), same machine conditions as above. An earlier full run gave byte-identical files (all 98 files of `out/n5` and `out/n6`).

- search and writing: n = 5 in 21 s (4 passes of 5 to 6 s); n = 6 in 188 s (4 passes of 44 to 47 s, 5.9 s to write the 63 files: 106 MB of text, 6 809 733 cubes, 76 MB of memory);
- `verify`: n = 5 in 0.3 s, n = 6 in 57 s (all 63 classes);
- `cells`: n = 5 in 0.1 s, n = 6 in 5 s; the scout-rule 6D table, with its 36^6 and 48^6 grids, in 14 s and 1.5 GB;
- `cellgrid.py`: n = 5 in 3 s, n = 6 in 209 s (all 63 classes cell by cell, the largest grid 24^6);
- controls: about 5 minutes; reproduction of the scout-rule tables and their verification: about 10 minutes (mostly `cellgrid.py` on 61 classes of dimension 6);
- archives: `out/n5.tar.xz` 15 KB and `out/n6.tar.xz` 1.5 MB (xz -9).
