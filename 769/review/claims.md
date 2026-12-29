# Claims to check: Erdős problem 769, dissections of the cube into cubes

Problem #769: let c(n) be the least number such that for every k ≥ c(n) the unit n-cube can be dissected into k (smaller, axis-parallel) cubes. The published upper bounds we know of are c(5) ≤ 1891 and c(6) ≤ 246964 (Prather, arXiv:1910.06206, where h(n) = c(n) − 1 is the largest k with no dissection).

## Claims

1. c(5) ≤ 1712.
2. c(6) ≤ 187779.

## Evidence offered

For n = 5 (M = 31) and n = 6 (M = 63), one explicit dissection for every residue r modulo M = 2^n − 1:

- `claims/n5/r{r}.txt` for r = 0 … 30, and `claims/n5/summary.txt` with lines `r size s`.
- `claims/n6.tar.xz`, which unpacks to `n6/r{r}.txt` for r = 0 … 62 and `n6/summary.txt`.

Each file: first line `n s size`, then one line per cube `x_1 … x_n t`, meaning the cube [x_1, x_1 + t) × … × [x_n, x_n + t). The claimed dissection is of [0, s)^n into these cubes, with integer corners and sides.

The argument: splitting any one cube of a dissection into 2^n cubes of half its side raises the size by M. So a dissection of size k_r ≡ r (mod M) for every r gives every k ≥ k_r in that class, and so every k ≥ W − M + 1, where W = max_r k_r. The largest sizes claimed are W = 1742 (n = 5, r = 6) and W = 187841 (n = 6, r = 38).

## What to try

Try to refute the claims. Anything that breaks one of them counts: a file whose cubes overlap, leave a gap, stick out of [0, s)^n, or whose size or residue differs from the header or the summary; a missing class; an error in the argument from the files to the bound; or a mismatch between this notion of dissection and the one in the problem.
