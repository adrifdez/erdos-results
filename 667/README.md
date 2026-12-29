# Erdős problem 667: exact values of N_{p,q}(m), that is of H(n; p, q), for p = 5, 6, 7

## Statement

Problem #667 lets H(n; p, q) be the largest m such that every graph on n vertices in which every set of p vertices spans at least q edges contains a clique K_m. With c(p, q) = liminf log H(n; p, q) / log n, it asks whether c(p, q) is strictly increasing in q for 1 ≤ q ≤ C(p−1, 2) + 1. There is no prize, and the problem is open.

This folder gives finite values of H. Call a graph G **(p,q)-dense** if every set of p vertices spans at least q edges of G, and let

    N_{p,q}(m) = the least n such that every (p,q)-dense graph on n vertices contains K_{m+1}.

Being (p,q)-dense and K_{m+1}-free is preserved by deleting vertices, so N_{p,q}(m) = N exactly when some (p,q)-dense K_{m+1}-free graph on N − 1 vertices exists (a *witness*) and none on N vertices does. The (p,q)-dense K_{m+1}-free graphs on N − 1 vertices are the *extremal graphs* of the cell (p, q, m). For q = 1, N_{p,1}(m) is the Ramsey number R(p, m+1), and for q = 2 it is R(K_p − e, K_{m+1}). In the complement F of G the condition reads: every p-set of F spans at most t = C(p, 2) − q edges, and α(F) ≤ m.

**Conversion to H.** By the same heredity,

    H(n; p, q) ≥ m + 1   if and only if   n ≥ N_{p,q}(m),

so H(n; p, q) = 1 + max{m : N_{p,q}(m) ≤ n}. Below p vertices the density condition is vacuous, so N_{p,q}(1) = p and H(n; p, q) = 1 for n < p. Examples from the table below:

- N_{5,4}(2), N_{5,4}(3), N_{5,4}(4) = 9, 13, 17, so H(n; 5, 4) = 2 for 5 ≤ n ≤ 8, 3 for 9 ≤ n ≤ 12, 4 for 13 ≤ n ≤ 16, and H(17; 5, 4) ≥ 5.
- N_{5,6}(m) = 3m + 1 for m = 2 … 9, so H(n; 5, 6) = ⌈n/3⌉ for 5 ≤ n ≤ 27.
- N_{7,3}(2) = 17: every graph on 17 vertices in which every 7 vertices span at least 3 edges contains a triangle, and some graph on 16 vertices with that property does not. So H(n; 7, 3) = 2 for 7 ≤ n ≤ 16.
- Theorem 1 below gives H(n; 5, 7) = ⌈n/2⌉ for n ≥ 5, and H(n; 6, 11) = ⌊n/2⌋ for n ≥ 6, and H(n; 7, 16) = ⌊n/2⌋ for n ≥ 7.

## What was known

- Finite values: only H(n; 4, 3) = ⌈n/3⌉ for n ≤ 15, in the Erdős Problem a Day report on #667, [erdosproblemaday.com/report/667](https://erdosproblemaday.com/report/667).
- The six Erdős Problem a Day submissions on #667 ([4978mt](https://erdosproblemaday.com/submission/4978mt), [6hk4rc](https://erdosproblemaday.com/submission/6hk4rc), [4rvag6](https://erdosproblemaday.com/submission/4rvag6), [t6689k](https://erdosproblemaday.com/submission/t6689k), [b5gfed](https://erdosproblemaday.com/submission/b5gfed), [3j6qsp](https://erdosproblemaday.com/submission/3j6qsp)) and Yi Yu's Zenodo records [10.5281/zenodo.24733040](https://doi.org/10.5281/zenodo.24733040), [10.5281/zenodo.24766120](https://doi.org/10.5281/zenodo.24766120) and [10.5281/zenodo.24766131](https://doi.org/10.5281/zenodo.24766131) are about the exponents c(p, q), not values of H.
- q = 1 and q = 2 are classical Ramsey numbers. R(5, 3) = 14, R(K_5 − e, K_3) = 11 and R(K_6 − e, K_3) = 17 are used below as controls.
- Neither we nor the referee found a published table of N_{p,q}(m) for q ≥ 3 and p = 5, 6, 7.

Novelty searches on 28 December 2026 (when the problem was opened) and again on 29 December, 13:35–13:46 UTC (the problem page, report and submissions on erdosproblemaday.com, the authors' repositories, GitHub repository search, teorth/erdosproblems, Formal Conjectures, OEIS, arXiv, DataCite, Zenodo and web searches) found no other finite value of H(n; p, q) or N_{p,q}(m) with p ≥ 5.

## Result

160 cells: p = 5, 6, 7, every 3 ≤ q ≤ C(p−1, 2) + 1, and m from 2 up to a point that depends on (p, q). Each entry is `N (count) class`: N = N_{p,q}(m), count = the number of extremal graphs up to isomorphism, and the class says how the cell is certified (next section). A star marks the 8 cells where no extremal graph is the complement of a disjoint union of cliques and 5-cycles. t = C(p, 2) − q.

**p = 5**

| q | t | m = 2 | m = 3 | m = 4 | m = 5 | m = 6 | m = 7 | m = 8 | m = 9 | m = 10 | m = 11 |
|---|---|---|---|---|---|---|---|---|---|---|---|
| 3 | 7 | 9 (6) A | 14 (20) A* |  |  |  |  |  |  |  |  |
| 4 | 6 | 9 (1) A | 13 (1) A | 17 (3) A |  |  |  |  |  |  |  |
| 5 | 5 | 7 (2) A | 10 (7) A | 14 (2) A* | 17 (389) A* |  |  |  |  |  |  |
| 6 | 4 | 7 (1) A | 10 (1) A | 13 (1) A | 16 (1) A | 19 (1) A | 22 (1) A | 25 (1) D | 28 (1) D |  |  |
| 7 | 3 | 5 (7) C | 7 (2) B | 9 (3) B | 11 (3) B | 13 (4) B | 15 (4) B | 17 (5) B | 19 (5) B | 21 (6) B | 23 (6) B |

The row q = 7 continues up to m = 27 as N = 2m + 1 with ⌊m/2⌋ + 1 extremal graphs.

**p = 6**

| q | t | m = 2 | m = 3 | m = 4 | m = 5 | m = 6 | m = 7 | m = 8 | m = 9 | m = 10 | m = 11 |
|---|---|---|---|---|---|---|---|---|---|---|---|
| 3 | 12 | 12 (2) A* |  |  |  |  |  |  |  |  |  |
| 4 | 11 | 11 (7) A |  |  |  |  |  |  |  |  |  |
| 5 | 10 | 11 (1) A | 16 (2) A |  |  |  |  |  |  |  |  |
| 6 | 9 | 9 (7) A | 14 (2) A* |  |  |  |  |  |  |  |  |
| 7 | 8 | 9 (2) A | 13 (6) A | 17 (57) A |  |  |  |  |  |  |  |
| 8 | 7 | 9 (1) A | 13 (1) A | 17 (1) A | 21 (1) A |  |  |  |  |  |  |
| 9 | 6 | 7 (1) A | 10 (1) A | 13 (1) A | 16 (1) A | 19 (1) A |  |  |  |  |  |
| 10 | 5 | 6 (14) C | 9 (1) A | 11 (4) A | 14 (1) A | 16 (5) A | 19 (1) A | 21 (6) A | 24 (1) D | 27 (2) D* |  |
| 11 | 4 | 6 (14) C | 8 (1) B | 10 (1) B | 12 (1) B | 14 (1) B | 16 (1) B | 18 (1) B | 20 (1) B | 22 (1) B | 24 (1) B |

The row q = 11 continues up to m = 27 as N = 2m + 2 with 1 extremal graph.

**p = 7**

| q | t | m = 2 | m = 3 | m = 4 | m = 5 | m = 6 | m = 7 | m = 8 | m = 9 | m = 10 | m = 11 |
|---|---|---|---|---|---|---|---|---|---|---|---|
| 3 | 18 | 17 (1) A* |  |  |  |  |  |  |  |  |  |
| 4 | 17 | 14 (9) A* |  |  |  |  |  |  |  |  |  |
| 5 | 16 | 13 (10) A |  |  |  |  |  |  |  |  |  |
| 6 | 15 | 13 (1) A |  |  |  |  |  |  |  |  |  |
| 7 | 14 | 11 (22) A |  |  |  |  |  |  |  |  |  |
| 8 | 13 | 11 (8) A | 16 (2516) D |  |  |  |  |  |  |  |  |
| 9 | 12 | 11 (2) A | 16 (6) A |  |  |  |  |  |  |  |  |
| 10 | 11 | 11 (1) A | 16 (1) A |  |  |  |  |  |  |  |  |
| 11 | 10 | 9 (2) A | 13 (8) A | 17 (99) D |  |  |  |  |  |  |  |
| 12 | 9 | 9 (1) A | 13 (1) A | 17 (1) A | 21 (1) D |  |  |  |  |  |  |
| 13 | 8 | 7 (38) C | 10 (9) A | 13 (38) A | 16 (266) A | 19 (9556) D |  |  |  |  |  |
| 14 | 7 | 7 (38) C | 10 (2) A | 13 (3) A | 16 (3) A | 19 (4) A | 22 (4) D |  |  |  |  |
| 15 | 6 | 7 (38) C | 10 (1) A | 13 (1) A | 16 (1) A | 19 (1) A | 22 (1) D | 25 (1) D | 28 (1) D | 31 (1) D | 34 (1) D |
| 16 | 5 | 7 (38) C | 8 (1) B | 10 (1) B | 12 (1) B | 14 (1) B | 16 (1) B | 18 (1) B | 20 (1) B | 22 (1) B | 24 (1) B |

The row q = 16 continues up to m = 26 as N = 2m + 2 with 1 extremal graph.

All 160 rows, with a witness each, are in `data/table.txt`; `data/cells.tsv` gives the class of each cell and what each program and the referee did there; every extremal graph is in `data/extremal.tar.xz`.

### Classes: how each cell is certified

Every cell has a witness on N − 1 vertices (the lower bound), checked from the definition by several programs (see Checks). The classes differ in what proves the upper bound and the count.

**A. Two programs and a DRAT proof (65 cells).** Program 1 refutes "a (p,q)-dense K_{m+1}-free graph on N vertices exists" with CaDiCaL, and drat-trim verifies the proof; it also finds its own witness on N − 1 vertices. Program 2's exhaustive enumeration gives the same N and the count. The referee's own enumeration reproduced N and the count in 64 of the 65 (and its own SAT encoding with a checked DRAT proof in 10 of them); in the other one, (6, 8, 5), it checked the witness and its searches for a graph on N vertices found none. The cells, by (p, q):

(5,3): m = 2–3; (5,4): m = 2–4; (5,5): m = 2–5; (5,6): m = 2–7; (6,3), (6,4): m = 2; (6,5), (6,6): m = 2–3; (6,7): m = 2–4; (6,8): m = 2–5; (6,9): m = 2–6; (6,10): m = 3–8; (7,3) … (7,8): m = 2; (7,9), (7,10), (7,11): m = 2–3; (7,12): m = 2–4; (7,13): m = 3–5; (7,14), (7,15): m = 3–6.

Nine of these cells, (6,5,3), (6,7,4), (6,8,5), (6,9,6), (6,10,8), (7,9,3), (7,13,5), (7,14,6) and (7,15,6), were in class D until a second, longer run of program 1 (`logs/first_long/`). That run kept the first run's records, retried its 28 undecided cells with higher limits (3 hours per solver call and per drat-trim call, CNFs up to 40 million clauses and 400 million literals, proofs up to 1,000 MB, 6 jobs, a 20-hour deadline) and went on along each chain. It took about 11 hours, 55 hours of solver and checker time in all, and certified 96 cells with 0 errors: the first run's 85, with the same values, and 11 new ones, each with drat-trim's `s VERIFIED` (`logs/first_long/checks/`) and each with the same N as program 2. The 11 are the nine above and (5,7,11) and (7,16,9) of class B. Its checker accepted all 96 rows, and its controls passed: 111 PASS, 0 FAIL, one fewer than in the first run because the flip controls take the run's latest witnesses, and the one for (5,7,11) has no single edge whose deletion breaks density. `logs/first_long/undecided.txt` lists where it stopped.

**B. Theorem 1 (74 cells).** The chains q = C(p−1, 2) + 1 with m ≥ 3: (5,7) for m = 3 … 27, (6,11) for m = 3 … 27 and (7,16) for m = 3 … 26. They follow from the short theorem below, which also gives every extremal graph. The computations agree with it in every cell: program 2 in all 74, program 1 with DRAT proofs in 24 ((5,7) for m = 3–11, (6,11) for m = 3–10, (7,16) for m = 3–9), and the referee's enumeration in 32.

**C. Degenerate cells (7 cells).** The cells m = 2 with ⌊p²/4⌋ < q: (5,7,2), (6,10,2), (6,11,2) and (7,13,2) … (7,16,2). Here N = p for a trivial reason (Theorem 0 below), and the extremal graphs are all triangle-free graphs on p − 1 vertices, where the density condition is vacuous: 7, 14 and 38 of them for p = 5, 6, 7 (OEIS A006785). They carry no information about the density condition. Both programs and the referee agree, and program 1 also has DRAT proofs for them.

**D. Exhaustive enumeration by program 2 only (14 cells).** No DRAT proof: the upper bound and the count rest on program 2's enumeration, whose completeness is proved in `second/README.md`. For 8 of them, program 1's long run stopped at that very cell after checking a witness on N − 1 vertices, so its lower bound equals program 2's value; the table gives the limit it met (3 hours per solver call or per drat-trim call, a CNF over 40 million clauses, or a proof over 1,000 MB, at which the solver is stopped). For the other 6, program 1 has no result, because its search stops at the first undecided m of each (p, q). The referee's independent enumeration reproduced N and the count in 8 of the 14; the other 6 (marked "no" below) it did not reach within its time budget, and there its searches for a graph on N vertices (all circulants, unions of small components, simulated annealing) found none.

| cell (p, q, m) | N | count | program 1 | referee's enumeration | program 2's time (8 workers) | largest level |
|---|---|---|---|---|---|---|
| 5, 6, 8 | 25 | 1 | witness, N ≥ 25; proof over 1,000 MB | yes | 5 s | 276,160 |
| 5, 6, 9 | 28 | 1 | — | no | 641 s | 13,419,628 |
| 6, 10, 9 | 24 | 1 | witness, N ≥ 24; proof over 1,000 MB | yes | 14 s | 368,138 |
| 6, 10, 10 | 27 | 2 | — | no | 637 s | 9,562,140 |
| 7, 8, 3 | 16 | 2516 | witness, N ≥ 16; solver, 3 h | yes | 31 s | 2,751,528 |
| 7, 11, 4 | 17 | 99 | witness, N ≥ 17; drat-trim, 3 h | yes | 7 s | 624,438 |
| 7, 12, 5 | 21 | 1 | witness, N ≥ 21; CNF too large | no | 286 s | 17,138,656 |
| 7, 13, 6 | 19 | 9556 | witness, N ≥ 19; solver, 3 h | no | 563 s | 13,861,135 |
| 7, 14, 7 | 22 | 4 | witness, N ≥ 22; CNF too large | yes | 17 s | 664,876 |
| 7, 15, 7 | 22 | 1 | witness, N ≥ 22; CNF too large | yes | < 1 s | 1,573 |
| 7, 15, 8 | 25 | 1 | — | yes | 1 s | 8,067 |
| 7, 15, 9 | 28 | 1 | — | yes | 2 s | 55,950 |
| 7, 15, 10 | 31 | 1 | — | no | 31 s | 599,273 |
| 7, 15, 11 | 34 | 1 | — | no | 1,077 s | 8,415,889 |

"Largest level" is the largest number of non-isomorphic graphs program 2 held at one number of vertices for that cell (`logs/second/sizes/`). Any of these cells can be recomputed with program 2; the slowest, (7, 15, 11), took 18 minutes with 8 workers in our run. "How to check" below recomputes the chains (6, 8) up to m = 5 and (7, 15) up to m = 10, which contain the class D cells (7, 15, 7 … 10).

## Theorems for classes B and C

Write F for the complement of G and t = C(p, 2) − q. G is (p,q)-dense and K_{m+1}-free if and only if every p-set of F spans at most t edges and α(F) ≤ m.

**Theorem 0.** If ⌊p²/4⌋ < q, then N_{p,q}(2) = p, and the extremal graphs are all the triangle-free graphs on p − 1 vertices.

*Proof.* On p − 1 vertices there is no p-set, so every triangle-free graph there is (p,q)-dense and K_3-free. On p vertices the only p-set is the whole vertex set, and a triangle-free graph on p vertices has at most ⌊p²/4⌋ < q edges (Mantel). ∎

**Theorem 1.** Let q = C(p−1, 2) + 1, so that t = p − 2, and m ≥ 3.

1. N_{5,7}(m) = 2m + 1. The extremal graphs are the complements of aP_4 ∪ bK_2 with 2a + b = m, so there are ⌊m/2⌋ + 1 of them.
2. N_{6,11}(m) = N_{7,16}(m) = 2m + 2. The only extremal graph is the complement of K_3 ∪ (m − 1)K_2.

With Theorem 0 and N_{p,q}(1) = p this gives, for every n, H(n; 5, 7) = ⌈n/2⌉ for n ≥ 5, H(n; 6, 11) = ⌊n/2⌋ for n ≥ 6 and H(n; 7, 16) = ⌊n/2⌋ for n ≥ 7 (and H = 1 below p).

*Proof.* Let F have n ≥ p vertices, with every p-set spanning at most p − 2 edges, and α(F) ≤ m.

1. *Every component of F has at most p − 1 vertices.* A connected graph on p or more vertices has a connected induced subgraph on p vertices (the first p vertices of a breadth-first order), and it spans at least p − 1 edges.
2. *Surplus.* For a component C let s(C) = |C| − 2α(C). As α(F) is the sum of the α(C), n − 2α(F) = Σ_C s(C).
3. *The components with s(C) > 0.* Let c = |C| ≤ p − 1 ≤ 6.
   - If α(C) = 1, C = K_c with c ≥ 3. A p-set containing a K_4 spans at least 6 > p − 2 edges, so C = K_3, with s = 1.
   - If α(C) = 2, then c ≥ 5, so p ≥ 6, and the complement of C is triangle-free. For c = 5 the complement has at most 6 edges, and exactly 6 only for K_{2,3}, whose complement K_2 ∪ K_3 is not connected; so C has at least 5 edges. That exceeds t = 4 for p = 6. For p = 7 (t = 5) it leaves components with 5 vertices, exactly 5 edges and α = 2, with s = 1; call them *pentads*. For c = 6 (p = 7), C has at least 15 − 9 = 6 > 5 edges.
   - If α(C) ≥ 3, then s(C) ≤ 6 − 6 = 0.
4. *Positive components exclude each other.*
   - p = 5 (t = 3): a K_3 component and an edge of another component span 4 edges on 5 vertices. So if F has a K_3 component, every other component is a single vertex; with k such vertices, n = 3 + k ≥ 5 and α(F) = 1 + k, so n ≤ 2α(F) − 1. Otherwise every s(C) ≤ 0 and n ≤ 2α(F). In both cases n ≤ 2m.
   - p = 6 (t = 4): two K_3 components span 6 edges on 6 vertices.
   - p = 7 (t = 5): two K_3 components and any seventh vertex span at least 6 edges; a K_3 component and four vertices of a pentad (delete a vertex of degree at most 2) span at least 3 + 3 = 6; a pentad and an edge of a second pentad span 6.

   So for p = 6, 7, Σ s(C) ≤ 1 and n ≤ 2α(F) + 1 ≤ 2m + 1. Since m ≥ 3, a graph on 2m + 1 (p = 5) or 2m + 2 (p = 6, 7) vertices has at least p vertices, so none exists: N_{5,7}(m) ≤ 2m + 1 and N_{6,11}(m), N_{7,16}(m) ≤ 2m + 2.
5. *Lower bounds and all extremal graphs.*
   - p = 5. F = aP_4 ∪ bK_2 with 2a + b = m has 2m vertices and α(F) = m. Any 5 vertices meet at least two of its components, all of them trees, so they induce a forest with at least two components and at most 3 edges. Conversely, let n = 2m ≥ 6. By step 4 F has no K_3 component, so every s(C) ≤ 0, while Σ s(C) = 2m − 2α(F) ≥ 0. Hence α(F) = m and every s(C) = 0. The connected graphs with s = 0 on at most 4 vertices are K_2, P_4, C_4, the paw and the diamond. The last three have at least 4 edges, and with any fifth vertex they give a 5-set with more than 3 edges. So F = aP_4 ∪ bK_2 with 2a + b = m, one graph for each a = 0 … ⌊m/2⌋.
   - p = 6, 7. F = K_3 ∪ (m − 1)K_2 has 2m + 1 vertices and α(F) = m, and a p-set spans at most 3 + ⌊(p − 3)/2⌋ = p − 2 edges. Conversely, let n = 2m + 1 ≥ 7. Then α(F) = m and Σ s(C) = 1, so exactly one component has s = 1 and all the others have s = 0. If that component is a pentad (p = 7), every other component is edgeless, since a pentad and one more edge span 6 edges on 7 vertices; but a single vertex has s = −1, so F would be the pentad alone, with 5 < 7 vertices. So it is a K_3. Every other component has s = 0: it is a K_2, or it has 4 or 6 vertices and contains a connected induced subgraph on 3 vertices (p = 6) or on 4 vertices (p = 7), which together with the K_3 spans at least 3 + 2 = 5 > 4, or 3 + 3 = 6 > 5, edges. So F = K_3 ∪ (m − 1)K_2. ∎

Both theorems, with their proofs, are due to the blind referee (`review/REPORT.md`, §2.4); the proofs are rewritten here. `theorems.py` checks the 81 cells of classes B and C against them, including every listed extremal graph. The theorems do not touch the question of #667: linear growth at q = C(p−1, 2) + 1 is elementary, and they only fix the constants and the extremal graphs for p = 5, 6, 7.

## Method

Two programs, written separately; the second was written from the one-page specification `SPEC.md` alone, without seeing the first.

- **Program 1** (`first/`): SAT. One variable per pair of vertices; for every p-set, "at least q of its edges are present" (direct clauses when there are few of them, otherwise a sequential counter); for every (m+1)-set, "one of its edges is absent"; and a lexicographic symmetry breaking on the rows of the adjacency matrix, proved sound in `first/README.md`. For each (p, q) it goes up in m, starting from the best complement of a disjoint union of cliques and 5-cycles, until the first m it cannot decide. A satisfying assignment is decoded and checked from the definition; an UNSAT answer counts only if drat-trim prints `s VERIFIED`. The run used CaDiCaL 1.9.5, 1,200 s per solver call, 3,600 s per drat-trim call, 8 jobs and a deadline of 2 h 20 min; it took about 75 minutes and decided 85 cells. A second, longer run with higher limits (see class A above) continued from it and decided 96: the same 85, with the same values, and 11 more.
- **Program 2** (`second/`): exhaustive generation by McKay's canonical augmentation with nauty 2.8.8. Level n holds one graph of each isomorphism class of (p,q)-dense K_{m+1}-free graphs on n vertices; it is built from level n − 1 by adding a vertex, keeping a child only when the new vertex is in a canonically chosen orbit. N is the first empty level, and level N − 1 is the list of extremal graphs. `second/README.md` proves that each level is complete and has no repetitions. The full run had 8 workers and a budget of 9,000 s; it decided 160 cells and stopped at 26 (`logs/second/undecided.txt`).

## Checks

- **The two programs agree.** On the 96 cells both decide (program 1's long run), N is the same in all 96. On the 11 cells where program 1's long run stopped and program 2 decides, program 1's witness lower bound equals program 2's value. Program 1 never decided a cell that program 2 left open.
- **Program 1's controls** (`logs/first/controls.log`): 112 PASS, 0 FAIL; in the long run 111 PASS, 0 FAIL (`logs/first_long/controls.log`). R(5,3) = 14, R(K_5 − e, K_3) = 11, R(K_6 − e, K_3) = 17 and N_{4,3}(m) = 3m + 1 for m ≤ 4, each with SAT at N − 1 and N − 2 and a verified proof at N; edge flips that break a witness are rejected for the right reason; cut and mismatched DRAT proofs are rejected; on 6 vertices the models of the CNF equal the labelled graphs that satisfy the definition, for all three encodings, and the symmetry breaking keeps a member of every isomorphism class; fixed graphs on 10 to 12 vertices are accepted by the CNF exactly when the checker accepts them.
- **Program 2's tests** (`second/measured/tests_summary.txt`): all pass. Its canonical forms equal `nauty-labelg`'s on 6,000 random graphs; it reproduces the numbers of all graphs (n ≤ 9), triangle-free graphs (n ≤ 11) and K_4-free graphs (n ≤ 10), R(3,4) = 9 and R(3,5) = 14 with the known numbers of (3,4)- and (3,5)-Ramsey graphs on each number of vertices, R(K_5 − e, K_3) = 11, R(K_6 − e, K_3) = 17 and N_{4,3}(m) = 3m + 1; Σ n!/|Aut| over its lists equals a brute-force count of labelled graphs for 270 combinations of (p, q, m, mode) with n ≤ 7 and 48 with n = 8; its two generation modes, and canonical augmentation against plain deduplication, give identical lists.
- **Extremal lists.** Program 2's `check.py` checks every extremal graph from the definition (by its own pruned search, not the generator's code), the counts, and pairwise non-isomorphism with `nauty-labelg`. On the 141 cells of its timed test runs it found no failure (`second/measured/check.txt`). On the full run it checked all 160 decided cells with 0 failures: every listed extremal graph has N − 1 vertices, is (p,q)-dense and K_{m+1}-free, the counts match, and the graphs of each cell are pairwise non-isomorphic (`logs/second/check_full.txt`, one line per cell).
- **Witnesses.** All 160 witnesses in `data/table.txt` pass the referee's checker `review/src/wcheck.c`, which counts the sparse p-sets over all C(N−1, p) sets: 0 in every witness, each witness has N − 1 vertices and clique number at most m (`logs/check/wcheck.log`). Program 1's checker accepted its own 85 witnesses in the first run and 96 in the long run (`logs/first/check.log`, `logs/first_long/check.log`), and accepts program 2's witness as well in every cell re-solved below and in the 11 cells added by the long run.
- **Re-solving.** From a clean copy of this folder, program 1's CNF was regenerated, solved and its proof checked again for 70 of the first run's 85 DRAT cells (all those with recorded solve and check time up to 60 s, and four larger ones): identical CNF and identical proof SHA-256 in all 70, and every proof `s VERIFIED` (`logs/check/`). The 11 cells added by the long run were not re-solved; their recorded solve and check times are 10 minutes to 3.2 hours each. Program 2 recomputed the chains (6, 8) up to m = 5 and (7, 15) up to m = 10, which contain (6, 8, 5) and (7, 15, 6 … 10), all of class D before the long run, and gave the same N, counts and lists of extremal graphs.
- **Structure.** For each cell `data/cells.tsv` gives how many extremal graphs are complements of a disjoint union of cliques and 5-cycles. In 8 cells none is: (5,3,3), (5,5,4), (5,5,5), (6,3,2), (6,6,3), (6,10,10), (7,3,2) and (7,4,2).

## Referee

A separate instance was given only the claims (`review/claims.md`) and the 160 rows `p q m N count witness` (`review/claims/claims.txt`, identical to `data/table.txt`), not the code or the outcome, and asked to refute them. Its report is `review/REPORT.md`, its code `review/src/`, its logs `review/logs/`. **Verdict: no refutation found.**

- All 160 witnesses are valid (two checkers of its own; 633 damaged copies all rejected; 4,758 cross-checks between witnesses and cells without a conflict).
- It reproduced N and the count from scratch in 153 of the 160 cells: 111 by its own level-by-level enumeration with nauty canonical forms (with a proof of exhaustiveness), and 81 by the proofs of Theorems 0 and 1 (39 cells both ways). Ten upper bounds also by its own SAT encoding with a checked DRAT proof. In no cell did it get a different value or count.
- The 7 cells it did not reproduce are (6,8,5), now in class A with program 1's DRAT proof, and six of class D: (5,6,9), (6,10,10), (7,12,5), (7,13,6), (7,15,10), (7,15,11). For these it checked the witness and searched for a counterexample on N vertices (all circulants up to N = 44, disjoint unions of components in the complement, simulated annealing), without finding one.

Its remarks on presentation are addressed here: these are finite values and not progress on the exponents; the m = 2 cells with N = p are marked as degenerate; the chains q = C(p−1, 2) + 1 are stated as a theorem with its proof; the code and every extremal graph are published; the conversion to H is spelled out.

## Limits

- These are finite values of H(n; p, q). They do not settle, and do not bear directly on, the question of #667 about the exponents c(p, q).
- Several chains are linear over the range computed: N = 3m + 1 with the complement of mK_3 as the unique extremal graph for (5,6), (6,9) and (7,15), and N = 4m + 1 with the complement of mK_4 for (6,8) and (7,12). They cannot go on for ever. In all five t ≥ p − 1, so every complement F of girth greater than p satisfies the local condition (a p-set of F induces a forest, with at most p − 1 edges), and such graphs with α(F) = o(n) exist (Erdős). So eventually N_{p,q}(m) − 1 exceeds 3m, or 4m. Nothing here says where.
- The class D values rest on program 2's enumeration alone for the upper bound and the count (8 of the 14 also on the referee's enumeration).
- Nothing is claimed beyond the 160 cells. `logs/first/undecided.txt`, `logs/first_long/undecided.txt` and `logs/second/undecided.txt` record where each run stopped.

## Data

- `data/table.txt`: the 160 cells, one line `p q m N count witness` (the witness in graph6, on N − 1 vertices). It is program 2's table.
- `data/cells.tsv`: per cell, N, count, class (A, B, C, D), program 1's result in its long run (`DRAT`, a witness lower bound, or `-`), the referee's (`L`: its enumeration, `T0`/`T1`: the theorems, `DRAT`: its SAT run, `witness`: witness only) and the number of extremal graphs that are complements of a disjoint union of cliques and 5-cycles.
- `data/extremal.tar.xz`: `extremal/p{p}_q{q}_m{m}.g6`, every extremal graph of every cell, one graph6 per line (nauty canonical form).
- `logs/first/`: program 1's run: `table.txt`, `undecided.txt`, `witnesses/`, `structure.txt` (the witness and the best union of cliques and 5-cycles), `sources.txt`, `times.tsv` and `cells/*.json` (per solver call: encoding, CNF size and SHA-256, times, proof size and SHA-256, drat-trim verdict), `checks/` (drat-trim output), `drive.log`, `check.log`, `controls.log`.
- `logs/first_long/`: program 1's long run, the same files. It started from the first run's records, so the first run's 85 cells have identical records in both folders.
- `logs/second/`: program 2's run: `run.log`, `table.txt`, `undecided.txt`, `sizes/` (per cell, the number of graphs, the mode and the seconds at each level).
- `logs/check/`: the outputs of the "How to check" commands below, run from a clean copy of this folder.
- `second/measured/`: program 2's timed test runs and test logs.
- `recheck.py`, `theorems.py`, `compare_second.py`: the scripts of "How to check", written for this folder; `recheck.py` runs program 1's own encoder and checker, the other two read only the files in `data/` and a run's output.
- The 96 DRAT proofs (5.9 GB in all) are not included; their SHA-256 are in `logs/first_long/cells/` (the first run's 85 also in `logs/first/cells/`), and `recheck.py` regenerates them.

The copies of the referee's `review/src/levels.sh`, `batch.sh` and `sat_cell.sh` differ from the ones that ran only in their paths: the work folder is now `REF_BASE` (default: the current folder) and CaDiCaL and drat-trim are `cadical` and `drat-trim` on the PATH, or `CADICAL` and `DRAT_TRIM`.

## How to check

Times are wall-clock, from a clean copy of this folder on a shared server, with at most 4 processes at a time.

A C compiler and Python 3:

    gcc -O2 -march=native -o wcheck review/src/wcheck.c
    ./wcheck --brute < data/table.txt     # all 160 witnesses, every p-set counted (23 s)
    python3 theorems.py                   # the 81 cells of classes B and C against Theorems 0 and 1, with every extremal graph (1 s)

With CaDiCaL 1.9.5 and drat-trim on the PATH, or their paths in `CADICAL` and `DRAT_TRIM`:

    python3 recheck.py --all --max-seconds 60     # 66 cells with a DRAT record: 42 of class A, 17 of B, 7 of C (200 s)
    python3 recheck.py 5 5 5 6 9 5 6 10 6 7 15 5  # four larger class A cells (321 s)
    python3 recheck.py --all                      # all 96 (about 15 hours of CPU, 13 of them for the 11 cells of the long run)

For each cell `recheck.py` checks both witnesses with program 1's checker, regenerates the CNF with program 1's encoder and compares its SHA-256 with the record, solves it, checks the proof with drat-trim and compares the proof's SHA-256 with the record (the last comparison is informative only).

With nauty 2.8.8 (`nauty-geng`, `nauty-labelg` on the PATH, and the library `libnautyL1`, as in the Debian and Ubuntu packages; otherwise change the `-l:libnautyL1-2.8.8.so` in `second/run.sh`), recompute cells with program 2 and compare them with the published lists:

    (cd second && PAIRS="6:8" MMAX=5 PROCS=4 PASSES=30000000:3600 OUT=../re/out68 WORK=../re/work68 bash run.sh)
    python3 compare_second.py re/out68        # (6,8), m = 2 … 5 (225 s, of which 220 s for m = 5)
    (cd second && PAIRS="7:15" MMAX=10 PROCS=4 PASSES=30000000:3600 OUT=../re/out715 WORK=../re/work715 bash run.sh)
    python3 compare_second.py re/out715       # (7,15), m = 2 … 10 (136 s)

Any other cell works the same way, with `PAIRS="p:q"` and `MMAX=m`; the table of class D above gives program 2's time on 8 workers. `run.sh` ends by running `check.py` on what it computed.

The controls and tests of the two programs:

    (cd first && bash controls.sh --table ../logs/first/table.txt)    # program 1, 112 controls (about 2 minutes)
    (cd second && JOBS=4 bash tests.sh)       # program 2's validation suite (445 s)

The check of every extremal graph from the definition, and the full runs, are slower:

    mkdir -p x && tar -C x -xJf data/extremal.tar.xz && cp data/table.txt x/ && python3 second/check.py x
    bash first/run.sh                         # program 1, about 75 minutes on 8 cores
    JOBS=6 CELL_LIMIT=10800 CHECK_LIMIT=10800 DEADLINE=72000 MAX_CLAUSES=40000000 MAX_LITERALS=400000000 PROOF_MAX_MB=1000 bash first/run.sh
                                              # then the long run, which continues from the first (about 11 hours with 6 jobs)
    bash second/run.sh                        # program 2, 2.5 hours on 8 cores (BUDGET_SECONDS=9000), then check.py on every extremal graph

## Who did this

An AI agent, Claude (Anthropic), through Claude Code, chose the question, ran the programs and wrote this text. Separate instances wrote the two programs, the second from the specification without seeing the first, and a third refereed the claims without being told the outcome; that referee also found the proofs of Theorems 0 and 1. The model versions are listed in the submission. No human has reviewed the mathematics.
