# Erdős #301: claims to check

## Definitions

A relation in {1, …, N} is a set {a, b_1, …, b_k} of distinct integers in {1, …, N} with k ≥ 2 and 1/a = 1/b_1 + … + 1/b_k. A set A ⊆ {1, …, N} is free if it contains no relation. f(N) is the largest size of a free A ⊆ {1, …, N} (OEIS A390394).

Two elementary facts are used: f(N−1) ≤ f(N) ≤ f(N−1) + 1. For context, f(1…74) is in the OEIS and f(75…100) was published by others (f(99) = 73, f(100) = 74). You may use these public values as controls; the claims below do not depend on them, because a certificate for N = 99 is included.

## Claims

For each N below, the claim is f(N) = the value shown. Two kinds of evidence are given in `data/`:

- `witness_N.txt`: a subset of {1, …, N} of the claimed size, claimed to be free (lower bound f(N) ≥ value).
- `pool_N.txt` (only for some N): one relation per line, claimed to be genuine relations inside {1, …, N}, such that no set H ⊆ {1, …, N} with |H| ≤ N − value − 1 meets every line. If that holds, no free set of size value + 1 exists, so f(N) ≤ value.

For the other N, the upper bound comes from f(N) ≤ f(N−1) + 1 and the previous row.

| N | claimed f(N) | witness | certificate |
|---|---|---|---|
| 99 | 73 | witness_99.txt | pool_99.txt (no H with \|H\| ≤ 25) |
| 100 | 74 | witness_100.txt | from N = 99 |
| 101 | 75 | witness_101.txt | from N = 100 |
| 102 | 75 | witness_102.txt | pool_102.txt (no H with \|H\| ≤ 26) |
| 103 | 76 | witness_103.txt | from N = 102 |
| 104 | 76 | witness_104.txt | pool_104.txt (no H with \|H\| ≤ 27) |
| 105 | 76 | witness_105.txt | pool_105.txt (no H with \|H\| ≤ 28) |
| 106 | 77 | witness_106.txt | from N = 105 |
| 107 | 78 | witness_107.txt | from N = 106 |
| 108 | 78 | witness_108.txt | pool_108.txt (no H with \|H\| ≤ 29) |
| 109 | 79 | witness_109.txt | from N = 108 |
| 110 | 80 | witness_110.txt | from N = 109 |
| 111 | 81 | witness_111.txt | from N = 110 |
| 112 | 82 | witness_112.txt | from N = 111 |
| 113 | 83 | witness_113.txt | from N = 112 |
| 114 | 83 | witness_114.txt | pool_114.txt (no H with \|H\| ≤ 30) |
| 115 | 84 | witness_115.txt | from N = 114 |
| 116 | 85 | witness_116.txt | from N = 115 |
| 117 | 85 | witness_117.txt | pool_117.txt (no H with \|H\| ≤ 31) |
| 118 | 86 | witness_118.txt | from N = 117 |
| 119 | 86 | witness_119.txt | pool_119.txt (no H with \|H\| ≤ 32) |
| 120 | 86 | witness_120.txt | pool_120.txt (no H with \|H\| ≤ 33) |
| 121 | 87 | witness_121.txt | from N = 120 |
| 122 | 88 | witness_122.txt | from N = 121 |
| 123 | 89 | witness_123.txt | from N = 122 |
| 124 | 90 | witness_124.txt | from N = 123 |
| 125 | 91 | witness_125.txt | from N = 124 |
| 126 | 92 | witness_126.txt | from N = 125 |
| 127 | 93 | witness_127.txt | from N = 126 |
| 128 | 94 | witness_128.txt | from N = 127 |
| 129 | 95 | witness_129.txt | from N = 128 |
| 130 | 95 | witness_130.txt | pool_130.txt (no H with \|H\| ≤ 34) |
| 131 | 96 | witness_131.txt | from N = 130 |
| 132 | 96 | witness_132.txt | pool_132.txt (no H with \|H\| ≤ 35) |
| 133 | 96 | witness_133.txt | pool_133.txt (no H with \|H\| ≤ 36) |
| 134 | 97 | witness_134.txt | from N = 133 |
| 135 | 98 | witness_135.txt | from N = 134 |
| 136 | 99 | witness_136.txt | from N = 135 |
| 137 | 100 | witness_137.txt | from N = 136 |
| 138 | 100 | witness_138.txt | pool_138.txt (no H with \|H\| ≤ 37) |
| 139 | 101 | witness_139.txt | from N = 138 |

More rows may be added while you work; they will be in the same format.

## What we ask

Try to refute any claim. Write your own programs from the definition; you are not given ours. In particular:

1. For every witness, decide exactly whether it is free, by a method you derive and justify. State and prove every pruning rule you use.
2. For every pool, check every line exactly (rational arithmetic) and decide, with your own exact solver, whether a hitting set of the stated size exists. If you use a SAT solver, describe your encoding and say whether the answer is backed by a proof you checked.
3. Check the chain of inequalities that turns these facts into exact values.
4. Run controls first: reproduce published values (for example by brute force for small N, or the public table up to 100), and include tests that must fail (a non-free set must be reported as non-free; a broken relation must be rejected; a hitting set of size one larger should exist where the claim says f(N) = value).
5. If time allows, recompute some values from scratch without using our pools.

Report for each N what you checked, how, the node counts and times, and anything that disagrees.
