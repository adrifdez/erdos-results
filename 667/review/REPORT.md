VERDICT: NO REFUTATION FOUND

# Referee report: restricted Ramsey values N_{p,q}(m) for Erdős problem #667

Scope of this review: the 160 cells listed in `review/claims/claims.txt`, under the definition in `review/claims.md`. I read only those two files. All code was written from scratch for this review and is in `review/src/`; the logs are in `review/logs/`. All computation ran on a shared compute server, in a work folder of its own, under `taskset -c 0-7 nice -n 10`, normally with at most 4 CPU-bound processes at a time; there were a few short overlaps with a fifth, light process. Total wall time on that machine was about 1 h 35 min, from 04:39 to 06:13 CET.

## Summary

- **No refutation found.**
- **Witnesses.** All 160 are valid: N − 1 vertices, (p,q)-dense and K_{m+1}-free, each checked twice, with 633 damaged controls all rejected. No witness, nor any induced subgraph of one, contradicts any other claimed cell (4758 cross-checks).
- **Exact values and counts.** I reproduced N and the count from scratch in 153 of the 160 cells. In none of the cells I reproduced do my value and count differ from the claim:
  - 111 cells by an exhaustive level-by-level enumeration with nauty canonical forms (method L, proof of exhaustiveness in §2.1);
  - 81 cells (the chains q = C(p−1,2)+1 up to m = 27, and the seven degenerate m = 2 cells) by a short proof by hand (§2.4), which also gives the exact list of extremal graphs. 39 of these 81 were also reproduced by method L.

  Ten upper bounds were confirmed a second time by SAT with a checked DRAT proof (method S).
- **Not reproduced:** 5 6 9, 6 8 5, 6 10 10, 7 12 5, 7 13 6, 7 15 10, 7 15 11 (7 cells). These rest only on the witnesses (lower bound) and on my negative searches.
- **Counterexample searches at N vertices** all came up empty:
  - all circulants, for N ≤ 44 (143 cells);
  - all disjoint unions of components in the complement, using all connected graphs on at most 8 vertices plus 24 larger graphs (Petersen, Heawood, McGee and the large components of the witness complements) (all 160 cells);
  - simulated annealing.
- **Literature.** No conflict found. The Ramsey controls R(3,3), R(3,4), R(3,5) = 14 and R(K_5 − e, K_3) = 11 are reproduced, but none of the claimed cells is a classical Ramsey number, and I found no published table of these cells.
- **Defects of presentation and scope** are listed in §5. The main ones:
  - the long chains are a simple theorem rather than a computation;
  - seven m = 2 cells are degenerate;
  - no code is supplied;
  - the link to the exponent question of #667 is indirect.

## 0. Notation

G is the graph in the claim and H = complement(G). Let t = C(p,2) − q. Then:

- G is (p,q)-dense if and only if every p-set of H spans at most t edges.
- G is K_{m+1}-free if and only if α(H) ≤ m.

When n < p, the density condition is vacuous. The claims follow this convention: for the m = 2 cells with N − 1 < p, the counts 7, 14 and 38 are the numbers of all triangle-free graphs on 4, 5 and 6 vertices.

## 1. Witnesses (task item 1)

Program: `src/wcheck.c`, logs in `logs/wcheck.log` and `logs/wcheck_brute.log`.

- I wrote my own graph6 parser. Its output was compared edge by edge with nauty's `showg -e` on all 160 witnesses, with 0 mismatches (`logs/parse_vs_showg.log`). Re-encoding each parsed witness gives back the exact claimed string in 160 of 160 cases.
- For every witness the program computes:
  - the number of vertices n;
  - the clique number ω, by exact branch and bound;
  - the minimum number of edges over all 5-sets, 6-sets and 7-sets, by exact enumeration with monotone pruning.
- A second, unpruned pass (`--brute`) counts the p-sets that span fewer than q edges, enumerating all C(n,p) sets. For the 55-vertex p = 7 witnesses this is C(55,7) ≈ 2.0·10^8 sets each.
- **Result: all 160 witnesses PASS.** Each has n = N − 1, is (p,q)-dense, and has ω ≤ m. The brute pass finds 0 bad p-sets in every witness. Every witness has ω = m, except the 7 degenerate m = 2 cells (5 7 2, 6 10 2, 6 11 2, 7 13..16 2), whose witness is the empty graph on p − 1 vertices.
- **Controls that must fail** (`src/make_controls.py`, 633 damaged graphs, all rejected):

  | Damage | Rejected |
  |---|---|
  | delete a vertex | 160/160 |
  | add an isolated vertex | 160/160 |
  | complete vertices 0..m into a K_{m+1} | 160/160 |
  | empty a p-set | 153/153 (applicable when n ≥ p) |

- **Cross-cell consistency** (`src/crosscheck.py`, `logs/crosscheck.log`). Each witness W was tested against every claimed cell (p',q',m',N'). If W is (p',q')-dense and K_{m'+1}-free, it must have at most N' − 1 vertices. There were 4758 applicable pairs and 0 violations. The claimed values also satisfy, with 0 violations:
  - monotonicity: N non-increasing in q and non-decreasing in p;
  - the step inequality N_{p,q}(m+1) ≥ N_{p,q}(m) + 1, from adding a dominating vertex. This is valid when N_{p,q}(m) − 1 ≥ p, so that every (p−1)-set S has an outside vertex w and hence e(S) ≥ q − (p−1).

## 2. Exact values and counts from scratch (task item 2)

### 2.1 Method L: level-by-level extension with isomorph rejection

Code: `src/extend.c` (the C extender), `src/levels.sh` (the driver) and `src/batch.sh`. Canonical labelling uses nauty `labelg`; duplicates are removed with `sort -u`.

Let P = P_{p,q,m} be the property "(p,q)-dense and K_{m+1}-free". P is hereditary: deleting a vertex keeps it, because every p-set of the smaller graph is a p-set of the larger one, and so is every clique.

Start with L_1 = {K_1}. For each representative G ∈ L_n, the extender lists every set X ⊆ V(G) such that the graph G+X (a new vertex v adjacent exactly to X) satisfies:

- (a) G+X ∈ P;
- (b) v has maximum degree in G+X.

L_{n+1} is the set of canonical forms of all such G+X. The program reports N = the first n with L_n = ∅, and count = |L_{N−1}|.

**Proof that L_n is exactly the set of isomorphism classes of P-graphs on n vertices.**

Every member of L_n satisfies P, by the check below. For the converse, use induction on n. Let H be a P-graph on n+1 vertices and let v* be a vertex of maximum degree in H. Then H − v* satisfies P, because P is hereditary. By induction H − v* ≅ G ∈ L_n through some bijection φ. Put X = φ(N_H(v*)). Then G+X ≅ H, so G+X satisfies P, and the new vertex has degree deg_H(v*), which is maximum. So X is listed and H's class is in L_{n+1}.

Since G ∈ P already, G+X ∈ P is equivalent to two conditions on X:

- (i) G[X] is K_m-free;
- (ii) for every (p−1)-set S ⊆ V(G), |S ∩ X| ≥ d(S) := q − e(S).

The depth-first search decides the vertices one at a time and cuts a branch only in three cases, each of which kills every completion of the branch:

- **Include u while X ∩ N(u) already contains K_{m−1}.** Every completion then contains K_m in X, hence K_{m+1} in G+X. Conversely, any K_m inside the final X has a last-added vertex, and that vertex would have been refused at this test. So (i) holds exactly at the leaves.
- **Exclude u while some (p−1)-set S ∋ u already has more than |S| − d(S) excluded vertices.** Every completion then has |S ∩ X| < d(S), so the p-set S ∪ {v} spans fewer than q edges. At a leaf every S has been checked against its final count, so (ii) holds exactly.
- **|X| plus the number of undecided vertices is less than Δ(G).** Then the final |X| is below Δ(G), and (b) fails.

Condition (b) is also tested exactly at the leaves. Hence the enumeration is complete, and the counts are counts of isomorphism classes.

**Validation of method L.**

- **Known Ramsey numbers and critical-graph counts** (q = 1, plus one q = 2 value). The (p,1)-dense condition says "no independent p-set".

  | Number | My N | My count of critical graphs |
  |---|---|---|
  | R(3,3) = 6 | 6 | 1 |
  | R(3,4) = 9 | 9 | 3 (as both (3,1,3) and (4,1,2)) |
  | R(3,5) = 14 | 14 | 1 |
  | R(K_5 − e, K_3) = 11 | 11 | 2 |

  These are the values quoted in claims.md, reproduced from scratch (`logs/levels_{3_1_2,3_1_3,4_1_2,5_1_2,5_2_2}_nofilter.log`).
- **Filter on and off.** 41 cells were run with the degree filter (b) switched off. The 27 cells that also completed with the filter on have identical class counts at every level, under both settings.

### 2.2 Method S: SAT with DRAT, used as an independent upper-bound check

Encoder: `src/sat_encode.py`, run by `src/sat_cell.sh`.

- **Variables:** one per pair of vertices in G, on N vertices.
- **Clique constraint:** one clause per (m+1)-set.
- **Density constraint, one per p-set**, encoded in one of three ways:
  - directly, by the C(C(p,2), q−1) clauses "these t+1 pairs are not all non-edges";
  - by an at-least-q sequential counter;
  - by an at-most-t sequential counter on the non-edges (Sinz).
- **Symmetry breaking:**
  - vertices 0..m−1 are forced to form a K_m;
  - the vertices m..N−1 are forced to appear in lexicographically non-increasing order of their adjacency vectors to {0..m−1}.

  This is sound whenever every (p,q)-dense K_{m+1}-free graph on N vertices contains a K_m, that is, when N ≥ N_{p,q}(m−1). I use it only where that bound has been verified by method L (for m = 2 a K_2 exists trivially). Given such a graph, relabel a K_m as 0..m−1 and sort the remaining vertices by their adjacency vectors to it.
- **Checking:** CaDiCaL returns UNSAT, and drat-trim checks the proof.
- **Positive controls:** the same encoder on N − 1 vertices returns SAT for 5 5 3, 5 6 3, 6 5 2, 7 8 2 and 7 15 3.

**Results of method S** (logs `logs/sat_*.log`; small cells in `logs/sat_small_controls_2.log`):

| Cell (p q m N) | CaDiCaL at N | drat-trim |
|---|---|---|
| 5 4 4 17 | UNSAT, 22 s | VERIFIED, 28 s |
| 5 5 5 17 | UNSAT, 143 s | VERIFIED, 257 s |
| 5 6 5 16 | UNSAT, 0.7 s | VERIFIED, 0.7 s |
| 6 9 5 16 | UNSAT, 32 s | VERIFIED, 42 s |
| 6 10 6 16 | UNSAT, 33 s | VERIFIED, 41 s |
| 5 5 3 10, 5 6 3 10, 6 5 2 11, 7 8 2 11, 7 15 3 10 | UNSAT | VERIFIED; the same encoder answers SAT on N − 1 vertices |
| 6 5 3 16 | UNSAT, 395 s | stopped by me after 2 minutes on a 159 MB proof, to free the core for method L |
| 7 13 5 16 | no answer in 600 s | — |
| 7 3 2 17 | no answer in 300 s (`logs/sat_small_controls.log`) | — |

- The K_m symmetry breaking needs N_{p,q}(m−1) ≤ N, and method L verified that bound in every case used. For the m = 2 cells only an edge is fixed.
- So method S confirms the upper bound independently in **10 claimed cells**, all of them also reproduced by method L. 6 5 3 16 is UNSAT, but without a checked proof.
- The p = 7 encodings for N ≥ 16 (millions of counter variables) are too large for this time budget. So, apart from these ten cells, the upper bounds rest on method L or on Theorems 0 and 1.

### 2.3 Results of the exhaustive computations

Method L agrees with the claim, on both N and the count of extremal graphs, in **every cell it completed: 111 of 160 cells, with no disagreement** (logs `logs/levels_*.log`, extremal graphs in `logs/extremal/`). The table below gives, for each (p,q):

- the m reproduced by method L, with the largest class count met at any level;
- the m covered by the proofs of §2.4;
- the m reproduced by neither.

Cells not reproduced by any method of mine (p q m): 5 6 9, 6 8 5, 6 10 10, 7 12 5, 7 13 6, 7 15 10, 7 15 11 (7 cells). In each of these, either the intermediate levels grow past 10^6 classes, or the run would clearly not finish within my 2-hour budget. The main batch gave 300 s per cell. Three cells that timed out there were rerun without that limit, on one pipeline each, and completed in agreement with the claim:

| Cell (p q m) | Time | Peak level size |
|---|---|---|
| 7 15 9 | 364 s | 56k |
| 6 10 9 | 1131 s | 368k |
| 7 14 7 | 1580 s | 665k |

Extrapolating from consecutive cells of the same chains, 7 15 10, 5 6 9 and 6 10 10 would each need well over an hour: level 16 had 72k classes, level 17 had 1.9M, and level 17 had 383k, respectively, all still growing. The other three were still growing fast at the last level computed:

| Cell (p q m) | Last level computed | Classes |
|---|---|---|
| 6 8 5 | 13 | 2.26M |
| 7 13 6 | 13 | 1.47M |
| 7 12 5 | 11 | 291k, growing about 6× per level |

For the cells not reproduced I have only:

- the verified witness, so N_{p,q}(m) ≥ N;
- the consistency checks of §1;
- the counterexample searches of §3, all negative.

| p | q | claimed m | reproduced by method L (largest level) | covered by Theorem 0/1 | not reproduced |
|---|---|---|---|---|---|
| 5 | 3 | 2–3 | 2–3 (35191) | — | — |
| 5 | 4 | 2–4 | 2–4 (1435937) | — | — |
| 5 | 5 | 2–5 | 2–5 (181487) | — | — |
| 5 | 6 | 2–9 | 2–8 (276160) | — | 9 |
| 5 | 7 | 2–27 | 2–20 (445) | 2–27 | — |
| 6 | 3 | 2 | 2 (251) | — | — |
| 6 | 4 | 2 | 2 (80) | — | — |
| 6 | 5 | 2–3 | 2–3 (1154016) | — | — |
| 6 | 6 | 2–3 | 2–3 (9088) | — | — |
| 6 | 7 | 2–4 | 2–4 (1127810) | — | — |
| 6 | 8 | 2–5 | 2–4 (3635) | — | 5 |
| 6 | 9 | 2–6 | 2–6 (214041) | — | — |
| 6 | 10 | 2–10 | 2–9 (368138) | 2 | 10 |
| 6 | 11 | 2–27 | 2–9 (101) | 2–27 | — |
| 7 | 3 | 2 | 2 (39104) | — | — |
| 7 | 4 | 2 | 2 (3615) | — | — |
| 7 | 5 | 2 | 2 (789) | — | — |
| 7 | 6 | 2 | 2 (223) | — | — |
| 7 | 7 | 2 | 2 (87) | — | — |
| 7 | 8 | 2–3 | 2–3 (2751528) | — | — |
| 7 | 9 | 2–3 | 2–3 (52232) | — | — |
| 7 | 10 | 2–3 | 2–3 (2986) | — | — |
| 7 | 11 | 2–4 | 2–4 (624438) | — | — |
| 7 | 12 | 2–5 | 2–4 (13069) | — | 5 |
| 7 | 13 | 2–6 | 2–5 (45029) | 2 | 6 |
| 7 | 14 | 2–7 | 2–7 (664876) | 2 | — |
| 7 | 15 | 2–11 | 2–9 (55950) | 2 | 10–11 |
| 7 | 16 | 2–26 | 2–9 (226) | 2–26 | — |

### 2.4 Proofs by hand for the chains q = C(p−1,2)+1 and the degenerate m = 2 cells

These cover 81 cells, among them the long chains that no exhaustive search can reach (m up to 27, N up to 56).

**Theorem 0 (degenerate m = 2 cells).** If ⌊p²/4⌋ < q, then N_{p,q}(2) = p, and the extremal graphs are all triangle-free graphs on p − 1 vertices.

*Proof.* Any triangle-free graph on p − 1 vertices is vacuously (p,q)-dense. On p vertices the only p-set is V itself, and by Mantel's theorem a triangle-free graph has at most ⌊p²/4⌋ < q edges. ∎

The counts of triangle-free graphs on 4, 5 and 6 vertices are 7, 14 and 38 (OEIS A006785); method L reproduces them too. This covers 5 7 2, 6 10 2, 6 11 2 and 7 13 2, 7 14 2, 7 15 2, 7 16 2.

**Theorem 1 (q = C(p−1,2)+1, so t = p − 2, for p = 5, 6, 7 and m ≥ 3).**

- p = 5: N_{5,7}(m) = 2m + 1. The extremal graphs are the complements of aP_4 ∪ bK_2 with 2a + b = m, so there are ⌊m/2⌋ + 1 of them.
- p = 6 and p = 7: N_{6,11}(m) = N_{7,16}(m) = 2m + 2. The unique extremal graph is the complement of K_3 ∪ (m−1)K_2.

*Proof.* Work in H, with n ≥ p vertices, every p-set spanning at most p − 2 edges, and α(H) ≤ m.

1. **Components are small.** Every component has at most p − 1 vertices. A connected graph on at least p vertices has a connected induced subgraph on p vertices (a prefix of a BFS order), and that subgraph has at least p − 1 edges.

2. **Surplus.** Let s(C) = |C| − 2α(C). Then n − 2α(H) = Σ_C s(C).

3. **Components with s(C) > 0** have |C| ≤ 6.
   - If α(C) = 1, then C = K_c with c ≥ 3. K_4 already has 6 > p − 2 edges, and a p-set containing it exists. So only K_3 remains, with s = 1.
   - If α(C) = 2, then c ≥ 5 and complement(C) is triangle-free. For c = 5 this gives e(C) ≥ 4, and e(C) = 4 forces C = K_2 ∪ K_3, which is disconnected. So e(C) ≥ 5, which is impossible for p = 6 (t = 4). For p = 7 (t = 5) it allows only components F with 5 vertices and exactly 5 edges (s = 1). For c = 6, e(C) ≥ 15 − 9 = 6 > 5, impossible.
   - If α(C) ≥ 3, then s ≤ 0 since c ≤ 6.

4. **Two positive components cannot coexist.**
   - p = 5: K_3 plus any edge elsewhere gives 4 > 3 edges on 5 vertices.
   - p = 6: K_3 ∪ K_3 spans 6 > 4 edges.
   - p = 7: K_3 ∪ K_3 plus one more vertex gives 6 > 5. K_3 together with 4 vertices of F spans at least 3 + 3 edges, after deleting a vertex of degree at most 2 from F. F ∪ F, through F plus an edge of the other copy, gives at least 6 edges.

   Hence for p ∈ {6, 7}, Σ s ≤ 1 and n ≤ 2m + 1.

   For p = 5: if some K_3 is present, every other component is an isolated vertex. Then n = 3 + k and α = 1 + k, and n ≥ 5 gives n ≤ 2α − 1. Otherwise Σ s ≤ 0. In both cases n ≤ 2m.

   These bounds apply to a hypothetical H on 2m + 1 vertices (p = 5) or 2m + 2 vertices (p = 6, 7), which has at least p vertices for m ≥ 3. That gives the upper bounds.

5. **Equality.**
   - p = 6, 7 with n = 2m + 1: then α = m, there is exactly one positive component, and every other component has s = 0. The components with s = 0 are K_2, the connected 4-vertex graphs with α = 2 (P_4, C_4, paw, diamond), and for p = 7 the 6-vertex graphs with α = 3.
     - Next to a K_3, any of these other than K_2 yields a violating p-set: 3 edges plus at least 2 edges on 3 connected vertices (p = 6), or 3 edges plus at least 3 edges on 4 connected vertices (p = 7).
     - Next to an F (p = 7), any component with an edge gives F plus that edge, 6 > 5 edges. So F would be alone, giving n = 5, m = 2.

     Hence H = K_3 ∪ (m−1)K_2. This graph satisfies the condition, because a p-set spans at most 3 + ⌊(p−3)/2⌋ = p − 2 edges.
   - p = 5 with n = 2m: there is no K_3, every component has s = 0, and α = m. The diamond has 5 > 3 edges. C_4 and the paw have 4 edges, so with any fifth vertex they exceed 3. Hence H = aP_4 ∪ bK_2, and each of these satisfies the condition: a 5-set meets at least two components, each of which is a forest piece, so it spans at most 5 − 2 = 3 edges. ∎

Script check (`src/summarize.py`, column "proof"): the formulas of Theorems 0 and 1 agree with all 81 claimed cells they cover, values and counts alike. Method L independently reproduces these chains up to the m listed in §2.3.

**Remark (reduction for the chain p = 5, q = 6, t = 4).** Suppose every 5-set of H spans at most 4 edges. Then:

- A triangle has at most one further neighbour in total, so its component is K_3 or the paw.
- A C_4 is a whole component.
- C_5, K_4 and the diamond cannot occur.
- Every other component has girth at least 6.

Replacing a paw or a C_4 by two triangles strictly increases the order. Hence N_{5,6}(m) − 1 = max_j [3(m−j) + g_6(j)], where g_6(j) is the largest order of a graph of girth at least 6 with α ≤ j. The claimed chain (N = 3m+1, unique extremal graph the complement of mK_3) is therefore equivalent to g_6(j) < 3j for all 1 ≤ j ≤ m.

This makes the chain plausible, since a girth-6 graph on at most 27 vertices has maximum degree at most α and low average degree. It must eventually fail, because g_6(j) is superlinear. I did not prove it for m = 9. Analogous statements hold for the other "mK_3" and "mK_4" chains (t ≥ p − 1), where any graph of girth greater than p is allowed. That is why none of them can continue for ever (§5.3).

## 3. Searches for counterexamples at N vertices (task item 3)

- **Circulants** (`src/circ.c`, `logs/circulants.log`). For every claimed cell with N ≤ 44 (143 cells), I tested all 2^{⌊N/2⌋} circulant graphs on N vertices. By vertex-transitivity, it suffices to check the cliques and p-sets that contain vertex 0. **No circulant is (p,q)-dense and K_{m+1}-free in any of these cells.**
- **Disjoint unions in the complement** (`src/unions.py`, `logs/unions_*.log`). G is the join of complements, that is, H is a disjoint union of components. The library contains:
  - every connected graph on at most 8 vertices (nauty `geng -c`, restricted by edge count) whose own p-set profile is at most t;
  - the Petersen, Heawood and McGee graphs;
  - every component with more than 8 vertices found in the complements of the 160 witnesses (24 extra graphs).

  This covers unions of cliques and 5-cycles among much else. An exact dynamic programme over Pareto-optimal profiles (the maximum edges in a j-subset, for j ≤ p) maximises the order subject to α ≤ m and "every p-set spans at most t edges". **For all 160 cells, the best union has at most N − 1 vertices.** It equals N − 1 in all of them, which is expected, since the library contains the components of every witness.
- **Simulated annealing** (`src/sa.c`, `logs/sa.log`). The cost is the number of K_{m+1} plus the total density deficit over p-sets, with incremental updates on edge flips. I ran 2 seeds × 15 s on N vertices for the largest claimed cell with N ≤ 30 of each (p,q). The smallest cost reached on N vertices was 2, and none of the 56 runs reached 0 (`logs/sa.log`).

- **Positive control:** on 9 vertices for the cell 5 5 3 (N = 10), the same program finds extremal graphs in under a second. It found 3 distinct classes out of the 7 (`logs/sa_positive_control.log`).
- **Probe on N − 1 vertices.** I also ran it on N − 1 vertices for 6 8 5, 7 12 5 and 7 14 7, to look for extremal graphs other than the claimed ones. It did not even recover the known extremal graphs there (minimum cost 35 to 50, `logs/sa_probe.log`), so this probe is uninformative and is not used as evidence.

## 4. Literature (task item 4)

- Values used as controls and reproduced: R(3,3) = 6, R(3,4) = 9, R(3,5) = 14 with a unique critical graph, and R(K_5 − e, K_3) = 11. All 160 claimed cells have q ≥ 3, so none of them is a classical Ramsey number. Through the complement, N_{p,q}(m) = R(F_{p,t+1}, K_{m+1}), where F_{p,t+1} is the family of graphs on p vertices with t + 1 edges.
- I found no published table of these numbers for q ≥ 3 and p ∈ {5, 6, 7}, so no published values were available to compare with these cells. Sources checked:
  - github.com/teorth/erdosproblems (#667 open, no OEIS entry);
  - the erdosproblemaday.com problem page, its report /report/667, and the six submissions listed there (3j6qsp, b5gfed, t6689k, 4rvag6, 6hk4rc, 4978mt).

  These give exponent results (c(p,q) bounds and strict steps) and one finite table, for p = 4, q = 3 only. Their exponent statements do not conflict with any claimed finite value. The problem page says that c(p, C(p−1,2)+1) = 1. Theorem 1 here gives the exact form: H(n;5,7) = ⌈n/2⌉ for n ≥ 5, and H(n;6,11) = H(n;7,16) = ⌊n/2⌋ for n ≥ 8.
- erdosproblems.com was not read.

## 5. Defects of scope and presentation (none breaks a claim)

1. **The relation to problem #667 is indirect.** #667 asks whether the exponent c(p,q) = liminf log H(n;p,q)/log n is strictly increasing in q. Finite values of N_{p,q}(m) for m ≤ 27 neither settle nor directly bear on that question. The submission should say they are finite data, not progress on the exponent question.
2. **Degenerate cells.** Seven cells (5 7 2, 6 10 2, 6 11 2, 7 13 2, 7 14 2, 7 15 2, 7 16 2) have N = p, for a trivial reason (Theorem 0). Their "extremal graphs" are all triangle-free graphs on p − 1 vertices, because the density condition is vacuous below p vertices. They are correct under the stated convention, but they carry no information about the density condition and should be marked as degenerate.
3. **The long chains are not computational results.** The chains q = C(p−1,2)+1 (77 cells, up to m = 27) follow from a short structural argument (Theorem 1). They should be presented as a theorem, with a proof, rather than as an output of exhaustive search. Many of the other chains (q = 6 for p = 5; q = 9 for p = 6; q = 15 for p = 7; q = 8 for p = 6; q = 12 for p = 7) are realised by H = mK_3 or mK_4. These chains cannot continue for all m. There t ≥ p − 1, so every graph of girth greater than p satisfies the local condition, and such graphs with α = o(n) exist. Eventually N_{p,q}(m) − 1 exceeds 3m or 4m. The claimed ranges are not affected, but the text should not suggest that the linear pattern persists.
4. **No code is supplied for the upper bounds and counts.** Only the witnesses can be checked without redoing the computation. For a public result, the code and the extremal graphs for each cell (all count graphs, not one witness) should be published.
5. **Notation.** H(n;p,q) ≥ m + 1 ⟺ n ≥ N_{p,q}(m) is correct, but a reader will want the conversion spelled out, for example H(n;6,11) = ⌊n/2⌋ for n ≥ 8 (from N_{6,11}(m) = 2m + 2).

## 6. Cell-by-cell table

Column notes:

- "levelwise" gives my N and count from method L.
- "proof" names Theorem 0 or 1.
- "SAT at N" means UNSAT with a checked DRAT proof.
- "circulants at N" reports that no circulant counterexample exists.
- "best union order" is the largest disjoint-union construction found, which must be at most N − 1.
- "SA min cost" is the smallest cost the annealing reached on N vertices; 0 would be a counterexample.

| p | q | m | N | count | witness | levelwise N/count | proof | SAT at N | circulants at N | best union order | SA min cost at N |
|---|---|---|---|---|---|---|---|---|---|---|---|
| 5 | 3 | 2 | 9 | 6 | PASS | 9/6 agree |  |  | none | 8 |  |
| 5 | 3 | 3 | 14 | 20 | PASS | 14/20 agree |  |  | none | 13 | 2 |
| 5 | 4 | 2 | 9 | 1 | PASS | 9/1 agree |  |  | none | 8 |  |
| 5 | 4 | 3 | 13 | 1 | PASS | 13/1 agree |  |  | none | 12 |  |
| 5 | 4 | 4 | 17 | 3 | PASS | 17/3 agree |  | UNSAT+DRAT | none | 16 | 11 |
| 5 | 5 | 2 | 7 | 2 | PASS | 7/2 agree |  |  | none | 6 |  |
| 5 | 5 | 3 | 10 | 7 | PASS | 10/7 agree |  | UNSAT+DRAT | none | 9 |  |
| 5 | 5 | 4 | 14 | 2 | PASS | 14/2 agree |  |  | none | 13 |  |
| 5 | 5 | 5 | 17 | 389 | PASS | 17/389 agree |  | UNSAT+DRAT | none | 16 | 3 |
| 5 | 6 | 2 | 7 | 1 | PASS | 7/1 agree |  |  | none | 6 |  |
| 5 | 6 | 3 | 10 | 1 | PASS | 10/1 agree |  | UNSAT+DRAT | none | 9 |  |
| 5 | 6 | 4 | 13 | 1 | PASS | 13/1 agree |  |  | none | 12 |  |
| 5 | 6 | 5 | 16 | 1 | PASS | 16/1 agree |  | UNSAT+DRAT | none | 15 |  |
| 5 | 6 | 6 | 19 | 1 | PASS | 19/1 agree |  |  | none | 18 |  |
| 5 | 6 | 7 | 22 | 1 | PASS | 22/1 agree |  |  | none | 21 |  |
| 5 | 6 | 8 | 25 | 1 | PASS | 25/1 agree |  |  | none | 24 |  |
| 5 | 6 | 9 | 28 | 1 | PASS | not reached |  |  | none | 27 | 79 |
| 5 | 7 | 2 | 5 | 7 | PASS | 5/7 agree | T0 agree |  | none | 4 |  |
| 5 | 7 | 3 | 7 | 2 | PASS | 7/2 agree | T1 agree |  | none | 6 |  |
| 5 | 7 | 4 | 9 | 3 | PASS | 9/3 agree | T1 agree |  | none | 8 |  |
| 5 | 7 | 5 | 11 | 3 | PASS | 11/3 agree | T1 agree |  | none | 10 |  |
| 5 | 7 | 6 | 13 | 4 | PASS | 13/4 agree | T1 agree |  | none | 12 |  |
| 5 | 7 | 7 | 15 | 4 | PASS | 15/4 agree | T1 agree |  | none | 14 |  |
| 5 | 7 | 8 | 17 | 5 | PASS | 17/5 agree | T1 agree |  | none | 16 |  |
| 5 | 7 | 9 | 19 | 5 | PASS | 19/5 agree | T1 agree |  | none | 18 |  |
| 5 | 7 | 10 | 21 | 6 | PASS | 21/6 agree | T1 agree |  | none | 20 |  |
| 5 | 7 | 11 | 23 | 6 | PASS | 23/6 agree | T1 agree |  | none | 22 |  |
| 5 | 7 | 12 | 25 | 7 | PASS | 25/7 agree | T1 agree |  | none | 24 |  |
| 5 | 7 | 13 | 27 | 7 | PASS | 27/7 agree | T1 agree |  | none | 26 |  |
| 5 | 7 | 14 | 29 | 8 | PASS | 29/8 agree | T1 agree |  | none | 28 | 2 |
| 5 | 7 | 15 | 31 | 8 | PASS | 31/8 agree | T1 agree |  | none | 30 |  |
| 5 | 7 | 16 | 33 | 9 | PASS | 33/9 agree | T1 agree |  | none | 32 |  |
| 5 | 7 | 17 | 35 | 9 | PASS | 35/9 agree | T1 agree |  | none | 34 |  |
| 5 | 7 | 18 | 37 | 10 | PASS | 37/10 agree | T1 agree |  | none | 36 |  |
| 5 | 7 | 19 | 39 | 10 | PASS | 39/10 agree | T1 agree |  | none | 38 |  |
| 5 | 7 | 20 | 41 | 11 | PASS | 41/11 agree | T1 agree |  | none | 40 |  |
| 5 | 7 | 21 | 43 | 11 | PASS | not reached | T1 agree |  | none | 42 |  |
| 5 | 7 | 22 | 45 | 12 | PASS | not reached | T1 agree |  |  | 44 |  |
| 5 | 7 | 23 | 47 | 12 | PASS | not reached | T1 agree |  |  | 46 |  |
| 5 | 7 | 24 | 49 | 13 | PASS | not reached | T1 agree |  |  | 48 |  |
| 5 | 7 | 25 | 51 | 13 | PASS | not reached | T1 agree |  |  | 50 |  |
| 5 | 7 | 26 | 53 | 14 | PASS | not reached | T1 agree |  |  | 52 |  |
| 5 | 7 | 27 | 55 | 14 | PASS | not reached | T1 agree |  |  | 54 |  |
| 6 | 3 | 2 | 12 | 2 | PASS | 12/2 agree |  |  | none | 11 | 2 |
| 6 | 4 | 2 | 11 | 7 | PASS | 11/7 agree |  |  | none | 10 | 4 |
| 6 | 5 | 2 | 11 | 1 | PASS | 11/1 agree |  | UNSAT+DRAT | none | 10 |  |
| 6 | 5 | 3 | 16 | 2 | PASS | 16/2 agree |  | UNSAT(no DRAT) | none | 15 | 7 |
| 6 | 6 | 2 | 9 | 7 | PASS | 9/7 agree |  |  | none | 8 |  |
| 6 | 6 | 3 | 14 | 2 | PASS | 14/2 agree |  |  | none | 13 | 6 |
| 6 | 7 | 2 | 9 | 2 | PASS | 9/2 agree |  |  | none | 8 |  |
| 6 | 7 | 3 | 13 | 6 | PASS | 13/6 agree |  |  | none | 12 |  |
| 6 | 7 | 4 | 17 | 57 | PASS | 17/57 agree |  |  | none | 16 | 11 |
| 6 | 8 | 2 | 9 | 1 | PASS | 9/1 agree |  |  | none | 8 |  |
| 6 | 8 | 3 | 13 | 1 | PASS | 13/1 agree |  |  | none | 12 |  |
| 6 | 8 | 4 | 17 | 1 | PASS | 17/1 agree |  |  | none | 16 |  |
| 6 | 8 | 5 | 21 | 1 | PASS | not reached |  |  | none | 20 | 95 |
| 6 | 9 | 2 | 7 | 1 | PASS | 7/1 agree |  |  | none | 6 |  |
| 6 | 9 | 3 | 10 | 1 | PASS | 10/1 agree |  |  | none | 9 |  |
| 6 | 9 | 4 | 13 | 1 | PASS | 13/1 agree |  |  | none | 12 |  |
| 6 | 9 | 5 | 16 | 1 | PASS | 16/1 agree |  | UNSAT+DRAT | none | 15 |  |
| 6 | 9 | 6 | 19 | 1 | PASS | 19/1 agree |  |  | none | 18 | 4 |
| 6 | 10 | 2 | 6 | 14 | PASS | 6/14 agree | T0 agree |  | none | 5 |  |
| 6 | 10 | 3 | 9 | 1 | PASS | 9/1 agree |  |  | none | 8 |  |
| 6 | 10 | 4 | 11 | 4 | PASS | 11/4 agree |  |  | none | 10 |  |
| 6 | 10 | 5 | 14 | 1 | PASS | 14/1 agree |  |  | none | 13 |  |
| 6 | 10 | 6 | 16 | 5 | PASS | 16/5 agree |  | UNSAT+DRAT | none | 15 |  |
| 6 | 10 | 7 | 19 | 1 | PASS | 19/1 agree |  |  | none | 18 |  |
| 6 | 10 | 8 | 21 | 6 | PASS | 21/6 agree |  |  | none | 20 |  |
| 6 | 10 | 9 | 24 | 1 | PASS | 24/1 agree |  |  | none | 23 |  |
| 6 | 10 | 10 | 27 | 2 | PASS | not reached |  |  | none | 26 | 18 |
| 6 | 11 | 2 | 6 | 14 | PASS | 6/14 agree | T0 agree |  | none | 5 |  |
| 6 | 11 | 3 | 8 | 1 | PASS | 8/1 agree | T1 agree |  | none | 7 |  |
| 6 | 11 | 4 | 10 | 1 | PASS | 10/1 agree | T1 agree |  | none | 9 |  |
| 6 | 11 | 5 | 12 | 1 | PASS | 12/1 agree | T1 agree |  | none | 11 |  |
| 6 | 11 | 6 | 14 | 1 | PASS | 14/1 agree | T1 agree |  | none | 13 |  |
| 6 | 11 | 7 | 16 | 1 | PASS | 16/1 agree | T1 agree |  | none | 15 |  |
| 6 | 11 | 8 | 18 | 1 | PASS | 18/1 agree | T1 agree |  | none | 17 |  |
| 6 | 11 | 9 | 20 | 1 | PASS | 20/1 agree | T1 agree |  | none | 19 |  |
| 6 | 11 | 10 | 22 | 1 | PASS | not reached | T1 agree |  | none | 21 |  |
| 6 | 11 | 11 | 24 | 1 | PASS | not reached | T1 agree |  | none | 23 |  |
| 6 | 11 | 12 | 26 | 1 | PASS | not reached | T1 agree |  | none | 25 |  |
| 6 | 11 | 13 | 28 | 1 | PASS | not reached | T1 agree |  | none | 27 |  |
| 6 | 11 | 14 | 30 | 1 | PASS | not reached | T1 agree |  | none | 29 | 14 |
| 6 | 11 | 15 | 32 | 1 | PASS | not reached | T1 agree |  | none | 31 |  |
| 6 | 11 | 16 | 34 | 1 | PASS | not reached | T1 agree |  | none | 33 |  |
| 6 | 11 | 17 | 36 | 1 | PASS | not reached | T1 agree |  | none | 35 |  |
| 6 | 11 | 18 | 38 | 1 | PASS | not reached | T1 agree |  | none | 37 |  |
| 6 | 11 | 19 | 40 | 1 | PASS | not reached | T1 agree |  | none | 39 |  |
| 6 | 11 | 20 | 42 | 1 | PASS | not reached | T1 agree |  | none | 41 |  |
| 6 | 11 | 21 | 44 | 1 | PASS | not reached | T1 agree |  | none | 43 |  |
| 6 | 11 | 22 | 46 | 1 | PASS | not reached | T1 agree |  |  | 45 |  |
| 6 | 11 | 23 | 48 | 1 | PASS | not reached | T1 agree |  |  | 47 |  |
| 6 | 11 | 24 | 50 | 1 | PASS | not reached | T1 agree |  |  | 49 |  |
| 6 | 11 | 25 | 52 | 1 | PASS | not reached | T1 agree |  |  | 51 |  |
| 6 | 11 | 26 | 54 | 1 | PASS | not reached | T1 agree |  |  | 53 |  |
| 6 | 11 | 27 | 56 | 1 | PASS | not reached | T1 agree |  |  | 55 |  |
| 7 | 3 | 2 | 17 | 1 | PASS | 17/1 agree |  |  | none | 16 | 7 |
| 7 | 4 | 2 | 14 | 9 | PASS | 14/9 agree |  |  | none | 13 | 2 |
| 7 | 5 | 2 | 13 | 10 | PASS | 13/10 agree |  |  | none | 12 | 4 |
| 7 | 6 | 2 | 13 | 1 | PASS | 13/1 agree |  |  | none | 12 | 8 |
| 7 | 7 | 2 | 11 | 22 | PASS | 11/22 agree |  |  | none | 10 | 2 |
| 7 | 8 | 2 | 11 | 8 | PASS | 11/8 agree |  | UNSAT+DRAT | none | 10 |  |
| 7 | 8 | 3 | 16 | 2516 | PASS | 16/2516 agree |  |  | none | 15 | 5 |
| 7 | 9 | 2 | 11 | 2 | PASS | 11/2 agree |  |  | none | 10 |  |
| 7 | 9 | 3 | 16 | 6 | PASS | 16/6 agree |  |  | none | 15 | 22 |
| 7 | 10 | 2 | 11 | 1 | PASS | 11/1 agree |  |  | none | 10 |  |
| 7 | 10 | 3 | 16 | 1 | PASS | 16/1 agree |  |  | none | 15 | 53 |
| 7 | 11 | 2 | 9 | 2 | PASS | 9/2 agree |  |  | none | 8 |  |
| 7 | 11 | 3 | 13 | 8 | PASS | 13/8 agree |  |  | none | 12 |  |
| 7 | 11 | 4 | 17 | 99 | PASS | 17/99 agree |  |  | none | 16 | 12 |
| 7 | 12 | 2 | 9 | 1 | PASS | 9/1 agree |  |  | none | 8 |  |
| 7 | 12 | 3 | 13 | 1 | PASS | 13/1 agree |  |  | none | 12 |  |
| 7 | 12 | 4 | 17 | 1 | PASS | 17/1 agree |  |  | none | 16 |  |
| 7 | 12 | 5 | 21 | 1 | PASS | not reached |  |  | none | 20 | 136 |
| 7 | 13 | 2 | 7 | 38 | PASS | 7/38 agree | T0 agree |  | none | 6 |  |
| 7 | 13 | 3 | 10 | 9 | PASS | 10/9 agree |  |  | none | 9 |  |
| 7 | 13 | 4 | 13 | 38 | PASS | 13/38 agree |  |  | none | 12 |  |
| 7 | 13 | 5 | 16 | 266 | PASS | 16/266 agree |  | open | none | 15 |  |
| 7 | 13 | 6 | 19 | 9556 | PASS | not reached |  |  | none | 18 | 5 |
| 7 | 14 | 2 | 7 | 38 | PASS | 7/38 agree | T0 agree |  | none | 6 |  |
| 7 | 14 | 3 | 10 | 2 | PASS | 10/2 agree |  |  | none | 9 |  |
| 7 | 14 | 4 | 13 | 3 | PASS | 13/3 agree |  |  | none | 12 |  |
| 7 | 14 | 5 | 16 | 3 | PASS | 16/3 agree |  |  | none | 15 |  |
| 7 | 14 | 6 | 19 | 4 | PASS | 19/4 agree |  |  | none | 18 |  |
| 7 | 14 | 7 | 22 | 4 | PASS | 22/4 agree |  |  | none | 21 | 100 |
| 7 | 15 | 2 | 7 | 38 | PASS | 7/38 agree | T0 agree |  | none | 6 |  |
| 7 | 15 | 3 | 10 | 1 | PASS | 10/1 agree |  | UNSAT+DRAT | none | 9 |  |
| 7 | 15 | 4 | 13 | 1 | PASS | 13/1 agree |  |  | none | 12 |  |
| 7 | 15 | 5 | 16 | 1 | PASS | 16/1 agree |  |  | none | 15 |  |
| 7 | 15 | 6 | 19 | 1 | PASS | 19/1 agree |  |  | none | 18 |  |
| 7 | 15 | 7 | 22 | 1 | PASS | 22/1 agree |  |  | none | 21 |  |
| 7 | 15 | 8 | 25 | 1 | PASS | 25/1 agree |  |  | none | 24 |  |
| 7 | 15 | 9 | 28 | 1 | PASS | 28/1 agree |  |  | none | 27 | 1951 |
| 7 | 15 | 10 | 31 | 1 | PASS | not reached |  |  | none | 30 |  |
| 7 | 15 | 11 | 34 | 1 | PASS | not reached |  |  | none | 33 |  |
| 7 | 16 | 2 | 7 | 38 | PASS | 7/38 agree | T0 agree |  | none | 6 |  |
| 7 | 16 | 3 | 8 | 1 | PASS | 8/1 agree | T1 agree |  | none | 7 |  |
| 7 | 16 | 4 | 10 | 1 | PASS | 10/1 agree | T1 agree |  | none | 9 |  |
| 7 | 16 | 5 | 12 | 1 | PASS | 12/1 agree | T1 agree |  | none | 11 |  |
| 7 | 16 | 6 | 14 | 1 | PASS | 14/1 agree | T1 agree |  | none | 13 |  |
| 7 | 16 | 7 | 16 | 1 | PASS | 16/1 agree | T1 agree |  | none | 15 |  |
| 7 | 16 | 8 | 18 | 1 | PASS | 18/1 agree | T1 agree |  | none | 17 |  |
| 7 | 16 | 9 | 20 | 1 | PASS | 20/1 agree | T1 agree |  | none | 19 |  |
| 7 | 16 | 10 | 22 | 1 | PASS | not reached | T1 agree |  | none | 21 |  |
| 7 | 16 | 11 | 24 | 1 | PASS | not reached | T1 agree |  | none | 23 |  |
| 7 | 16 | 12 | 26 | 1 | PASS | not reached | T1 agree |  | none | 25 |  |
| 7 | 16 | 13 | 28 | 1 | PASS | not reached | T1 agree |  | none | 27 |  |
| 7 | 16 | 14 | 30 | 1 | PASS | not reached | T1 agree |  | none | 29 | 32 |
| 7 | 16 | 15 | 32 | 1 | PASS | not reached | T1 agree |  | none | 31 |  |
| 7 | 16 | 16 | 34 | 1 | PASS | not reached | T1 agree |  | none | 33 |  |
| 7 | 16 | 17 | 36 | 1 | PASS | not reached | T1 agree |  | none | 35 |  |
| 7 | 16 | 18 | 38 | 1 | PASS | not reached | T1 agree |  | none | 37 |  |
| 7 | 16 | 19 | 40 | 1 | PASS | not reached | T1 agree |  | none | 39 |  |
| 7 | 16 | 20 | 42 | 1 | PASS | not reached | T1 agree |  | none | 41 |  |
| 7 | 16 | 21 | 44 | 1 | PASS | not reached | T1 agree |  | none | 43 |  |
| 7 | 16 | 22 | 46 | 1 | PASS | not reached | T1 agree |  |  | 45 |  |
| 7 | 16 | 23 | 48 | 1 | PASS | not reached | T1 agree |  |  | 47 |  |
| 7 | 16 | 24 | 50 | 1 | PASS | not reached | T1 agree |  |  | 49 |  |
| 7 | 16 | 25 | 52 | 1 | PASS | not reached | T1 agree |  |  | 51 |  |
| 7 | 16 | 26 | 54 | 1 | PASS | not reached | T1 agree |  |  | 53 |  |

Totals: `{'cells': 160, 'wit': 160, 'lev_agree': 111, 'lev_dis': 0, 'thm_agree': 81, 'thm_dis': 0, 'sat': 10, 'circ': 143, 'unions_ok': 160, 'unions_bad': 0, 'sa_found': 0}`
