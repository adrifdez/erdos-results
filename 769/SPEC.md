# Specification: dissections of a cube into few cubes, by residue class

Fix a dimension n and let M = 2^n − 1. A **dissection** of the cube [0, s]^n (s a positive integer) is a finite set of axis-parallel cubes [x_1, x_1 + t) × … × [x_n, x_n + t) with integer corners and integer sides t ≥ 1, contained in [0, s)^n, pairwise disjoint, whose union is [0, s)^n. Its **size** is the number of cubes.

Splitting one cube of a dissection into 2^n cubes of half the side (after scaling the grid by 2) raises the size by M. So if, for every residue r modulo M, some dissection has size k_r ≡ r (mod M), then every k ≥ max_r k_r − M + 1 is the size of a dissection of the unit cube (after scaling).

## What to compute

For n = 5 (M = 31) and n = 6 (M = 63): for every residue r mod M, a dissection whose size is ≡ r (mod M) and as small as your method finds, with the dissection written out explicitly. Report the largest of the M sizes, W, and the resulting bound c(n) ≤ W − M + 1.

Use any constructive method you like (for example dynamic programming over integer boxes with guillotine cuts, plus non-guillotine patterns), within a few hours on 8 cores. The current published bounds are c(5) ≤ 1891 and c(6) ≤ 246964; the goal is to beat them by as much as possible.

## Output

For each n and r, a file `out/n{n}/r{r}.txt`: first line `n s size`, then one line per cube `x_1 … x_n t`. A summary `out/n{n}/summary.txt` with lines `r size s`.

Also write a verifier that, from these files alone, checks that every cube lies in [0, s)^n, that no two cubes overlap, that the volumes sum to s^n, and that the size and its residue are as stated. It must be fast enough for dissections with a few hundred thousand cubes in dimension 6.
