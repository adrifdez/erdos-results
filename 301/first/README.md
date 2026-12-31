# Program 1: CEGAR for f(N)

`cegar301.c` (C, GMP, POSIX threads). Build: `gcc -O2 -march=native -pthread -o cegar301 cegar301.c -lgmp`.

Usage:

- `cegar301 N K pool_in pool_out prefix [per_a total_limit proof]` decides whether a free A ⊆ {1, …, N} with |A| ≥ K exists.
- `cegar301 check N file` decides whether the set in `file` is free.
- `cegar301 oracle N K pool` runs only the hitting-set search on a family.

The loop keeps a family P of relations (loaded from `pool_in`, every line rechecked with GMP).

1. Look for H with |H| ≤ N − K that meets every member of P:
   - first a weighted local search (swap moves, set weights raised while unmet);
   - if that fails, an exact branch and bound (Lemma 5 of the report): branch on the allowed elements of the unmet member with fewest of them, most frequent first; prune with a greedy packing of disjoint unmet members. The tree is cut at a depth with at least 64 subtrees per thread and the subtrees are shared among `ORACLE_THREADS` threads.
2. If no H exists, the answer is NONE: P is the certificate (Lemma 4), saved to `pool_out`, and the CNF of the same question is written to `prefix.cnf`.
3. Otherwise A = {1, …, N} ∖ H is searched for relations. For each a ∈ A, from the largest down, the b > a in A are grouped by their largest prime p ≥ 11, from the largest p down, and every subset of a group is tried. After each group the remainder must satisfy Lemma 2. Then come the multiples of 49, and then the bit-set question of Lemma 3. All arithmetic is exact (GMP integers scaled by L = lcm(1, …, N)). Up to `per_a` relations per a, and `total_limit` in all, are verified with GMP and added to P.
4. If A contains no relation, it is a witness (FOUND). Otherwise go back to step 1.

The local search only proposes candidates; every NONE comes from the exact search, and every FOUND from an exhaustive relation search on the final A.

Settings used: `per_a` 200, `total_limit` 100000, `LOCAL_STEPS` 200000, `ORACLE_THREADS` 7. `ladder301.py` (in `ladder/`) runs N = 2, 3, … with K = f(N−1) + 1, carrying the family from one N to the next.
