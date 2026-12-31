# Program 2: exhaustive decision

`ruler2.c` (C) was written separately from program 1, with a different design and no shared code. It only decides: does a ruler covering 1, …, N have score < p/q (or ≤ p/q)?

Build: `gcc -O3 -march=native -o ruler2 ruler2.c`.

Usage: `ruler2 N p q strict [split_level part parts]`. `strict` is 1 for < p/q and 0 for ≤ p/q.

- It starts from {0} and always branches on the least missing difference d (Lemma 2 of the report), trying every pair (y − d, y) with the lower mark in increasing order. Program 1 branches instead on the missing difference with fewest placements among the three least.
- It keeps a count per difference. A new mark is accepted only if no difference is repeated and every new difference e ≤ N satisfies (h(e) + 1)·q < p·e (or ≤), compared as integers. Program 1 uses a precomputed table of limits T(e).
- It prints `FOUND` with the marks, or `verdict NONE` once the whole tree has been searched, with the number of nodes visited.
- With `split_level part parts`, the nodes at that level are numbered in search order and each part explores those whose number is `part` modulo `parts`. The bound is the same in every part, so the numbering is the same and the parts cover the whole tree.

`../confirm/confirm1194.py` runs it with the strict bound < R_N for every N where R_N > R_{N−1}, in 2048 parts, and requires NONE from all of them. The other values follow because R_N does not decrease and the previous ruler already covers N.
