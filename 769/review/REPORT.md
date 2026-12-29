VERDICT: NO REFUTATION FOUND

> Published copy: the claims it checked are in `claims.md`; the data it calls `claims/n5` and `claims/n6.tar.xz` are `../data/n5` and `../data/n6.tar.xz` here (same files; the referee's copy of n5 also had a `round.txt` bookkeeping file, which is left out).

# Referee report: Erdős problem 769, claims c(5) ≤ 1712 and c(6) ≤ 187779

Scope. I read only `review/claims.md` and the data in `review/claims/` (`n5/` and `n6.tar.xz`). I did not open anything else under `problems/769/`. All code in `review/referee/src/` was written from scratch for this review. Heavy runs were done on a separate compute machine, pinned to 8 cores.

Inputs (SHA-256): `n6.tar.xz` 16190829c4bcc930…5220d3fe7, `n5/summary.txt` c776e21b0eaabb13…bdb1860b (full hashes in `logs/input_sha256.txt`). The extracted n6 files were hashed on both machines and are identical.

## 1. Each file is a dissection (all 94 files, three independent methods)

Each file was checked by three programs. They use different methods and each has its own strict parser: the header must have exactly 3 integers, every cube line exactly n+1 integers, no stray tokens or blank lines inside the file, and the number of cube lines must equal the header size.

| Program | Language | Method | Result |
|---|---|---|---|
| `cellcount.c` | C | A `uint8` counter per unit cell of [0,s)^n (s^n ≤ 16^6 = 16.8M cells). Every cube must lie inside the box with t ≥ 1 and x_i ≥ 0, and every cell must end with count exactly 1. The exact volume sum is also checked. | 94/94 PASS (`logs/cellcount.log`) |
| `pairwise.cpp` | C++ | No cell map. Checks containment, then that Σ t^n = s^n exactly (`__int128`), then disjointness by an exact half-open interval test on every pair of cubes that share a block of a 2×…×2 bucket grid. Every cube is registered in every block it meets, so any overlap is found: the intersection's lower corner is an integer point lying in a common block. Nothing is sorted by any coordinate. | 94/94 PASS, largest bucket 64, at most 3.4M pair tests per file (`logs/pairwise.log`) |
| `greedy_check.py` | Python | Sorts cubes lexicographically by the full corner and rebuilds the tiling greedily. Each cube's corner must be the lexicographically first free cell, and its cells must all be free. At the end no free cell may remain. | 94/94 PASS (`logs/greedy.log`) |

Together these show the following for every residue class: the header dimension is n; the header size equals the number of cubes; size mod (2^n−1) = r; every cube has integer side ≥ 1 and lies in [0,s)^n; no two cubes overlap; there are no gaps. For n = 5, s ∈ {1,3,4,6,8,9,12,18}; for n = 6, s ∈ {1,3,4,6,7,12,14,16}. The files contain 37,107 cubes for n = 5 and 6,606,936 for n = 6.

`summary_check.py` checks the following. Exactly one file `r{r}.txt` exists for each r = 0…M−1. `summary.txt` lists each r exactly once, with (size, s) equal to that file's header. The bound follows both from the formula and by brute force: it lists every k < W+3M with k < k_{k mod M} and takes the maximum plus one. Results: n = 5 gives W = 1742 (r = 6), bound 1712. n = 6 gives W = 187841 (r = 38), bound 187779. Both match the claims (`logs/summary_n5.log`, `logs/summary_n6.log`).

## 2. Controls that must fail (and two that must pass)

`make_controls.py` made 18 variants from each of six sources (n5 r6, n5 r30, n6 r38, n6 r2, n6 r36, n6 r0), 108 files in all. All three verifiers ran on each one. The result was **324/324 as expected** (`logs/controls.log`).

- Must PASS: an unchanged copy; one even-sided cube split into 2^n half-size cubes, with the header raised by M. This is the move behind the residue argument.
- Must FAIL:
  - a cube shifted by 1 along x_1, and another along x_n (volume and count unchanged);
  - one unit cube replaced by a copy of another unit cube (count, volume and residue all unchanged, so only an overlap/gap test can see it);
  - a duplicate appended with the header raised by 1;
  - a cube removed, once with the header lowered by 1 and once with it unchanged;
  - a cube pushed outside the box;
  - a negative coordinate;
  - a zero-side cube added with the header raised by 1. This matters: degenerate cubes would inflate k for free.
  - the header raised by M with no cubes added;
  - the wrong residue expected;
  - the box side in the header raised by 1;
  - a unit cube grown to side 2;
  - the corners of a unit cube and a side-2 cube swapped;
  - a garbage trailing line;
  - an extra field on a line.

The shift and replace-by-duplicate controls are rejected by all three programs even though volume and count are unchanged. `pairwise` rejects them on overlapping pairs alone.

Controls for the summary/bound checker (`logs/summary_controls.log`): a missing class file, two class files swapped, an edited summary row, and claimed bounds of 1711 and 1713 all FAIL. The genuine data PASSES. My first version crashed with a KeyError on the missing-class control instead of failing cleanly; I fixed it and re-ran.

## 3. End-to-end check of the critical window

The argument says every k ≥ W−M+1 is reachable. To test this without relying on it, `expand.py` built an explicit dissection for **every** k in the window [W−M+1, W]: for n = 5, 1712…1742; for n = 6, 187779…187841. It starts from the class file for k mod M and splits even-sided cubes into 2^n halves. When no even-sided cube is left, it doubles all coordinates. Each result was checked again with `cellcount` and `pairwise`, and its size had to equal k. **95/95 PASS** (`logs/window.log`), including an extra n = 5 case, k = 1890 (see §5). Since splitting adds M and M consecutive values are covered, every k ≥ 1712 (n = 5) and every k ≥ 187779 (n = 6) has a dissection.

## 4. The argument and the definition

- Argument. Splitting one cube into 2^n cubes of half the side replaces 1 cube with 2^n, so k becomes k+M. Suppose k ≥ W−M+1 and r = k mod M. If k < k_r, then k ≤ k_r − M ≤ W − M, which is a contradiction. So k ≥ k_r and k is reachable. Hence c(n) ≤ W−M+1: 1742−31+1 = 1712 and 187841−63+1 = 187779. Both are correct.
- Definition. In Formal Conjectures (`ErdosProblems/769.lean`), a tiling is k cubes, each with lower corner ℓ and side > 0, contained in [0,1]^n, such that every point of [0,1)^n lies in exactly one half-open cube ∏[ℓ_j, ℓ_j+side). c(n) is the least cutoff. The files use the same notion: half-open axis-parallel cubes with integer corners, scaled by 1/s. For integer x and t, a point p satisfies x ≤ p < x+t if and only if its cell ⌊p⌋ does, so a cell-exact partition is a point-exact partition of [0,s)^n. Sizes may differ, and homothetic means axis-parallel, as in the files. If rotated cubes were allowed, the set of feasible k could only grow, so the bound would still hold.
- k = 1. Class r = 1 uses the trivial dissection, k_1 = 1. If the trivial one-cube "dissection" were excluded, class 1 could use k = 2^n (32 or 64), which is still ≤ W. The bounds would not change.

## 5. Literature consistency, and a point the write-up should make

The bounds quoted in `claims.md` match Prather, arXiv:1910.06206, which gives h(5) ≤ 1890 and h(6) ≤ 246963. I got this from a crude text extraction of the PDF. Two remarks:

1. **The n = 5 claim disproves a published conjecture.** In its Discussion, Prather conjectures that the tilings T_6−i and T_8−i "produce the best known tilings for each case… This would set h(5) = 1890 and h(7) = 67374". The claims give h(5) ≤ 1711. The extra case in §3 builds an explicit 1890-cube dissection of the 5-cube: class 30 (k = 1456, s = 18) plus 14 splits. It is saved as `logs/n5_k1890_tiling.txt` (SHA-256 c6cbdb28…0fc33231), and both `cellcount`/`pairwise` on the VM and `greedy_check.py` locally accept it. So h(5) ≠ 1890. `claims.md` does not mention this. It is the most striking consequence, and it raises the bar for scrutiny, which these checks meet. The write-up should say so explicitly.
2. Prather's Table 1 gives the best known k_r for n = 5. Most classes in the claims match it exactly (for example r = 6: 1742 via T_8−6, r = 18: 1692, r = 28: 1547). The new worst class, r = 6, is therefore Prather's own value. The claimed improvements are at r = 5 (1803→1307), 11 (1809→1158), 17 (1691→947), 23 (1573→829), 24 (1915→1605) and 30 (1921→1456). r = 14 also seems lower (→603), but the extracted table entry for r = 14 reads "1647", which has residue 4, so that entry is a typo in the paper or an extraction error. The improvement from 1891 to 1712 rests on the new files for r = 5, 11, 24 and 30, the classes whose Prather values exceed 1742, and possibly on r = 14, whose true table value I could not read. All of them are verified above.

Attribution nit: Prather states that h(5) ≤ 1890 was "established" by Hudelson's tabulation and only restates it. c(6) ≤ 246964 is Prather's own. I did not search for post-2019 improvements beyond a quick look: Formal Conjectures (the main c(n) ≫ n^n question is marked solved negatively for odd n) and the teorth database (status "open (Lean)") show no specific values for n = 5 or 6. Novelty is outside this review.

## 6. Defects of scope or presentation (none refutes)

- `claims.md` says `n6.tar.xz` unpacks to `n6/r{r}.txt` and `n6/summary.txt`. It also contains `check.log`, `cost.txt`, `history.txt`, `round.txt` and an empty `verified` marker, and `n5/` contains an undocumented `round.txt`. These are the producer's own check output and search history, not evidence. Either document them or leave them out. The tar entries also store the owner and group name; for a public release, `--owner=0 --group=0 --numeric-owner` avoids this.
- State the results also as h(5) ≤ 1711 and h(6) ≤ 187778 to match Prather's notation. State that they are upper bounds only: nothing here bears on lower bounds for c(5) or c(6).
- Mention the refuted conjecture h(5) = 1890, credit the 1891 bound to Hudelson via Prather, and list which classes improve on Prather's Table 1.
- The file format leaves the coordinate order implicit (x_1…x_n, then t). It works, but say whether t is the last field in the README of the public data.

## 7. Limits of this review

All three verifiers come from one reviewer, although they are in three languages and use three methods (cell counting, exact pairwise intersection plus volume, greedy lexicographic reconstruction). The Prather comparison rests on my own zlib/text extraction of the arXiv PDF, not on a proper PDF renderer; the numbers quoted above should be checked against the PDF before they are cited.

## Reproduction

On a machine with gcc/g++ and python3, with the data unpacked into `data/n5` and `data/n6`:

```
gcc -O2 -o src/cellcount src/cellcount.c
g++ -O2 -std=c++17 -o src/pairwise src/pairwise.cpp
src/run_all.sh          # 3 verifiers × 94 files, ~18 s on 8 cores
src/run_controls.sh     # 108 control files × 3 verifiers
src/run_window.sh       # explicit dissections for every k in both windows, ~31 s, 0.5 GB peak
python3 -I src/summary_check.py claims/n5 5 1712
python3 -I src/summary_check.py data/n6 6 187779
```
