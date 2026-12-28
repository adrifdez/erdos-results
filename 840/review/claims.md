# Claims to referee

Definitions as in `../SPEC.md`: s(k, n) = max |A + A| over A ⊆ {1, …, n} with |A| = k (sums a + a included), and g(k, D) = max |A + A| over k-sets A ⊆ {0, …, D} with 0, D ∈ A.

## Claimed data

`claims/k{k}.txt` for k = 10, 11, 12, 13, one line per D from k − 1 to G(k) (55, 72, 85, 106):

    D g a_1 … a_k count

- g is claimed to equal g(k, D) exactly;
- a_1 … a_k is claimed to be a set attaining it;
- count is claimed to be the exact number of k-sets A ⊆ {0, …, D} with 0, D ∈ A and |A + A| = g(k, D), with a set and its reflection D − A counted separately.

Consequences claimed: s(k, n) = max over D ≤ n − 1 of g(k, D); the thresholds (least n with s(k, n) ≥ v) for n ≥ 38 are

- k = 11: 61 → 39, 62 → 45, 63 → 53, 64 → 58, 65 → 66, 66 → 73;
- k = 12: 65 → 38, 67 → 39, 69 → 41, 71 → 46, 73 → 49, 74 → 60, 75 → 69, 76 → 76, 77 → 83, 78 → 86;
- k = 13: 71 → 39, 73 → 41, 74 → 42, 75 → 44, 77 → 46, 79 → 47, 80 → 50, 81 → 53, 82 → 54, 83 → 55, 85 → 59, 86 → 64, 87 → 75, 88 → 85, 89 → 94, 90 → 102, 91 → 107;

and the least diameter of a k-set with |A + A| ≥ C(k+1, 2) − L, for L = 0, …, 6:

- k = 10: 55 50 46 39 30 30 29
- k = 11: 72 65 57 52 44 38 38
- k = 12: 85 82 75 68 59 48 48
- k = 13: 106 101 93 84 74 63 58

## Claimed certificates

The upper bounds at some thresholds have DRAT proofs: the formula "some A ⊆ {0, …, n − 1} with |A| = k has |A + A| ≥ v", split into cubes by (D, a_2), is unsatisfiable for each cube and drat-trim verifies each proof. Claimed certified: k = 10 up to n = 39 (v = 52), k = 11 up to n = 44 (v = 62), k = 12 up to n = 48 (v = 72), k = 13 up to n = 49 (v = 80). Formula generator: `../first/cnf840.py`; driver: `../first/certify_thresholds.py`; per-cube hashes: `../logs/first/drat_k{k}.detail`.

## Code

Two search programs were written for this: `../first/` (s840.c, README.md with the bound) and `../second/` (sumset_extremal.cpp, README.md with the bounds). Both READMEs state their pruning arguments.
