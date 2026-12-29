# Referee report: claim M_3(16) = 64

Referee: an AI (Claude, Anthropic), acting as an independent checker. No human has reviewed this report.
Date: 2026-12-29. Wall time used: about 2 h 20 min, 04:59–07:20 UTC on the compute machine. Every run used at most 8 workers. A few short single-thread tests briefly ran alongside them, also pinned to cores 0–7 (`taskset -c 0-7 nice -n 10`). The work folder is 15 MB; all DRAT proofs were deleted after checking.

## 0. Independence

- I read only `review/claims.md` and `review/claims/n16_64edges.txt` from the problem folder. All code in `src/` was written from scratch for this review.
- On the compute machine I worked only in my own work folder. I did not open any other job folder.
- Disclosure: while cleaning up my own processes I twice listed running `cadical`/`drat-trim` processes by name, and the listing incidentally showed command lines of other jobs (for example file names of the form `p600a/runs/n16_k3_E65/work/n16_k3_E65_D9_m13.cnf`). That reveals only that the other program also splits at least by a parameter called `D` (presumably maximum degree). I did not read any of those files. My split was designed and implemented (`sat600.py`, H mode) before that listing.
- Literature used only for the definition: the Formal Conjectures Lean files `ErdosProblems/600.lean` and `ErdosProblems/80.lean` (raw.githubusercontent.com). erdosproblems.com was not accessed.

## 1. Definition check

- Formal Conjectures defines e(n,r) as the least e such that every graph on `Fin n` with **at least** e edges, each edge in at least one triangle, has an edge in at least r triangles. With M_k(n) = max edges of a graph on n vertices with every edge in 1..k triangles, this gives exactly e(n,r) = M_{r-1}(n) + 1, as claims.md says. So the claim is equivalent to e(16,4) = 65.
- Wording issue (does not affect the numerical claim): claims.md describes e(n,r) as "the least m such that every graph on n vertices **with m edges** has an edge in at least r triangles or an edge in no triangle". Read literally ("exactly m edges"), m = 1 already satisfies this (a single edge lies in no triangle), so that sentence would give e(n,r) = 1. It should say "with at least m edges". The definition of M_k(n) itself (maximum over graphs with every edge in 1..k triangles, isolated vertices allowed) is unambiguous and is what I checked.
- Relation to problem 80 (Formal Conjectures `Erdos80.f c n` = least book number over graphs with ≥ cn² edges and every edge in a triangle): M_3(16) = 64 = 16²/4 means that at n = 16 every such graph with more than n²/4 edges has an edge in ≥ 4 triangles. This is stronger than the bound f_c(n) ≥ n/6 for c > 1/4 quoted in the Formal Conjectures file, which gives only ≥ 3 at n = 16, so it does not follow from that bound. claims.md does not state any further problem-80 consequence, so there is nothing else to check there.

## 2. Witness check (priority 1)

Program: `src/check_witness.py` (plain Python, set-based adjacency, recomputes everything from the edge list).
Log: `logs/witness_check.log`.

- Header `16 64`; 64 edge lines; 130 tokens as expected; all vertices in 0..15; no loops; no repeated edges (also checked as unordered pairs).
- 8-regular; 60 triangles; triangles per edge: 12 edges in exactly 2 triangles, 52 edges in exactly 3; no edge in 0 or ≥ 4 triangles.

**The witness is exactly as described. Lower bound M_3(16) ≥ 64 confirmed.**

Two further 64-edge graphs were checked with the same checker. One is `logs/sat_found_n16_k3_m64.txt`, the SAT model of the positive control, built with the witness's neighbourhood graph and 8-regular. The other is `logs/anneal/n16_m64_k3.txt`, found by local search from random starts, with degree sequence 9,8^14,7; so the extremal graph is not unique.

## 3. My exhaustive method

### 3.1 Encoding (`src/sat600.py`)

Variables x_uv for the 120 vertex pairs (some fixed to constants by the case split, see below). For every triple a<b<c a variable t_abc ⇔ x_ab ∧ x_ac ∧ x_bc (full equivalence, simplified when edges are constants). For every pair ab:
- x_ab → OR_c t_abc (at least one triangle);
- at most k of {t_abc : c} (Sinz sequential counter; unconditional, which is correct because all t_abc are false when x_ab is false).
Degree: for every vertex, at most Δ incident edges. Edge count: at least m edges (sequential counter on the negated literals).

### 3.2 Case split and why it is complete

Let G be any graph on n vertices with ≥ m edges and every edge in 1..k triangles. Let Δ be its maximum degree; nΔ ≥ 2m gives Δ ≥ ⌈2m/n⌉ (for n=16, m=65: Δ ≥ 9). Relabel so that a vertex of degree Δ is 0 and its neighbourhood N is {1..Δ}; R = {Δ+1..n−1}. Then:
- vertex 0 is adjacent exactly to 1..Δ and every vertex has degree ≤ Δ;
- H = G[N] has minimum degree ≥ 1 (edge 0u needs a triangle) and maximum degree ≤ k (the triangles on 0u are exactly the H-neighbours of u).

Three kinds of case:
- **H mode**: G[N] fixed to each graph in `nauty-geng -D k Δ` filtered to min degree ≥ 1 (one representative per isomorphism class; relabel N so that G[N] equals it).
- **free mode**: G[N] left free (used for Δ ≥ 12, where there are too many H).
- **degseq mode** (cross-check only): N relabelled so that H-degrees are non-decreasing; each non-decreasing sequence in [1,k]^Δ with even sum is one case, imposed by exact cardinality constraints.

Symmetry breaking in all modes: the vectors (x_{w,1},…,x_{w,Δ}) of the R-vertices are required to be lexicographically non-decreasing. Sound because permuting R changes nothing else (all R-vertices are non-adjacent to 0, and N, H are untouched), so the R-vertices can always be sorted.

Completeness of the H lists was checked independently (`src/count_check.c`, `logs/geng_count_check.log`). For each Δ, the sum over the listed classes of Δ!/|Aut(H)|, with |Aut(H)| computed by my own backtracking, equals the number of labelled graphs on Δ vertices with degrees in [1,k], computed by an independent dynamic program over degree vectors. They match for k = 3, Δ = 4..11, and for k = 2, Δ = 3..15. A missing or duplicated class would break the equality.

### 3.3 Proof checking

Every case: CNF written to disk, CaDiCaL 1.9.5 with a DRAT proof file. UNSAT is accepted only if `drat-trim` on that same CNF and proof prints `s VERIFIED` (or `s TRIVIAL UNSAT`). SAT answers are decoded into a graph and re-checked by a separate function (edge count, simple graph, triangles per edge recomputed from adjacency sets). Proofs and CNFs are deleted after checking.

### 3.4 Validation of the method against brute force

`src/bf.c` reads every graph from `nauty-geng` and computes the maximum edges with every edge in 1..k triangles, for k = 1..4.
- n ≤ 10: all graphs (n = 10: 12,005,168 graphs, 8 s).
- n = 11: all 902,893,994 graphs with min degree ≥ 2 (`logs/bf_n11_d2_part*.log`; 8 parts, 217 s wall), combined with n = 10 for graphs with an isolated vertex. A non-isolated vertex has degree ≥ 2 when every edge is in a triangle.

Brute-force values (n: k=1, k=2, k=3, k=4):
3: 3,3,3,3 · 4: 3,6,6,6 · 5: 6,8,10,10 · 6: 6,12,12,15 · 7: 9,15,16,18 · 8: 12,18,21,24 · 9: 18,21,27,28 · 10: 18,26,31,33 · 11: 21,30,36,40.

For every (n,k) with 3 ≤ n ≤ 10, k ≤ 3, plus k = 4 for 6 ≤ n ≤ 10, and for n = 11, k ≤ 3, the SAT method found a verified graph at m = M (H mode), and returned UNSAT, DRAT-verified, in every case at m = M + 1 (`logs/validate_small.log`, `logs/validate/`, `logs/pipeline.log`, `logs/runs/n11_*`). The degseq mode was validated the same way for (9,3), (10,3), (11,3), (10,2), (11,2), (9,4) (`logs/validate_degseq.log`). The cardinality and lex encodings were also unit-tested exhaustively for small sizes (`src/test_encodings.py`, 2,350 checks, 0 failures).

## 4. Results

### 4.1 Main claim: no 16-vertex graph with ≥ 65 edges and every edge in 1..3 triangles

Run `logs/runs/n16_k3_m65.jsonl`, n=16, k=3, m=65:

| Δ | mode | cases | result | CPU s (solve + DRAT) |
|---|------|-------|--------|---------|
| 9 | H | 741 | all UNSAT, DRAT verified | 7,502 |
| 10 | H | 2,382 | all UNSAT, DRAT verified | 3,552 |
| 11 | H | 7,399 | all UNSAT, DRAT verified | 1,843 |
| 12 | free | 1 | UNSAT, DRAT verified | 370 |
| 13 | free | 1 | UNSAT, DRAT verified | 4 |
| 14 | free | 1 | UNSAT, DRAT verified | 1 |
| 15 | free | 1 | UNSAT, DRAT verified | 1 |

Total 10,526 cases, 0 SAT, 0 errors, all 10,526 verdicts `s VERIFIED`. Wall time 1,688 s on 8 cores shared with other jobs (13,329 CPU-s). Positive control at the same size: with G[N(0)] set to the witness's own neighbourhood graph and m = 64, the same encoder returns SAT, and the model is a valid 64-edge graph.

**Partial cross-check without geng (degseq mode).** The same claim, Δ = 9..11, split by H-degree sequence instead of by H (`logs/runs/n16_k3_m65_degseq_D9-11.jsonl`). These cases are much harder: up to 913 s each. A watchdog stopped the run at a fixed deadline (07:15 UTC) and cleaned up; it also guarded against DRAT proofs using too much disk.
- Δ = 11: 35 of 36 sequences finished, all UNSAT and DRAT-verified. Not finished: 2,3^10.
- Δ = 10: 30 of 36 finished, all UNSAT and verified. Not finished: 1,1,3^8; 1,2,2,3^7; 1,3^9; 2^4,3^6; 2,2,3^8; 3^10.
- Δ = 9: 10 of 25 finished, all UNSAT and verified. Not finished: 1³2³3³, 1³2·3⁵, 1²2⁷, 1²2⁵3², 1²2³3⁴, 1²2·3⁶, 1·2⁷3, 1·2⁵3³, 1·2³3⁵, 1·2·3⁷, 2⁹, 2⁷3², 2⁵3⁴, 2³3⁶, 2·3⁸.

So this second split is **incomplete**: 75 of 97 cases, 4,213 CPU-s. It agrees with the main run wherever it finished, and it found no solution. The main result does not depend on it.

### 4.2 Control values

Upper bounds (UNSAT at M+1, same pipeline, every case DRAT-verified; `logs/pipeline.log`, `logs/runs/`):

| value | run | cases | result | wall |
|---|---|---|---|---|
| M_3(13) ≤ 45 | n13_k3_m46 | 10,797 | all UNSAT verified | 185 s |
| M_3(14) ≤ 52 | n14_k3_m53 | 10,798 | all UNSAT verified | 195 s |
| M_3(15) ≤ 60 | n15_k3_m61 | 10,525 | all UNSAT verified | 235 s |
| M_2(13) ≤ 39 | n13_k2_m40 | 213 | all UNSAT verified | 7 s |
| M_2(14) ≤ 44 | n14_k2_m45 | 315 | all UNSAT verified | 22 s |
| M_2(15) ≤ 51 | n15_k2_m52 | 463 | all UNSAT verified | 36 s |
| M_2(16) ≤ 57 | n16_k2_m58 | 657 | all UNSAT verified | 190 s |

Lower bounds: my local search found graphs with exactly 45, 52, 60 (k=3; n = 13, 14, 15) and 39, 44, 51, 57 (k=2; n = 13..16) edges, each found in the first restart (seconds), each re-checked with `check_witness.py` (`logs/anneal/n*_m*_k*.txt`, `logs/anneal_witness_checks.log`). **All seven control values are reproduced exactly.**

### 4.3 Heuristic search for 65+ edges (priority 3)

`src/anneal.c`: simulated annealing over graphs with a fixed number of edges, move = swap one edge with one non-edge, penalty 2 per edge in no triangle plus 2·(t−3) per edge in t > 3 triangles; restarts every 2·10^6 moves.
- Calibration: it finds every known extremal value above (including 64 at n=16) within about a second. Given 120 s each, it found nothing at any of the known-impossible values M+1 (n=11 m=37 k=3; n=13..15 at 46/53/61 for k=3; n=13..16 at 40/45/52/58 for k=2). Best penalties: 2 to 18.
- Search at n = 16, k = 3: 6 independent runs at m = 65 and 2 at m = 66, 1,200 s each on 8 cores (06:03:41 to 06:23:41 UTC). m = 65: 4,490 restarts, about 9.0·10^9 moves, nothing found. The best penalty was 2, meaning one edge still in 0 or in 4 triangles. m = 66: 1,231 restarts, about 2.5·10^9 moves, best penalty 8. Logs: `logs/anneal/n16_m65_seed*.txt`, `logs/anneal/n16_m66_seed*.txt`, `logs/anneal/calibration.log`.
- I also considered structured candidates by hand. Every 9-regular graph on 16 vertices has 72 edges. The two strongly regular graphs srg(16,9,4,6), the complements of the 4×4 rook's graph and of the Shrikhande graph, have every edge in exactly 4 triangles. Deleting an edge destroys 4 triangles and so lowers the count of at most 8 other edges. Each of the remaining 72 − f edges needs at least one decrease, so 8f ≥ 72 − f, which gives f ≥ 8 and at most 64 edges left. That route cannot beat 64. A second route: the 15-vertex extremal graph I found is 8-regular with every edge in exactly 3 triangles. A new vertex joined to a set S can only use edges of S that have spare capacity, and there are none. So S must be independent and the new edges lie in no triangle: that particular graph cannot be extended at all. This is only a heuristic remark about why the jump from 60 to 64 is small. An extremal 16-vertex graph need not contain an extremal 15-vertex graph.

## 5. What I could not check, and residual trust

- The SAT encoder is my own Python code. It was validated against brute force only up to n = 11, and by unit tests of the cardinality and lex gadgets. It has not been formally verified.
- I trust drat-trim as the proof checker and nauty `geng` as the generator. The geng lists I used were re-checked by the labelled-count identity (§3.2). In free and degseq mode geng is not used at all.
- The completeness of the split rests on the short argument in §3.2 (maximum-degree vertex, its neighbourhood graph, sorting R). I believe it is correct. It was also validated on all small cases, where it never lost a solution.
- I ran only one complete exhaustive split for n = 16. The geng-free degseq cross-check finished 75 of 97 cases (§4.1); 22 hard cases were not finished within the budget. I did not re-implement a DRAT checker. Search times include heavy contention from other jobs on the same 8 cores.
- A bug in my cleanup routine (substring path match) killed one of my own exploratory jobs (free mode, Δ = 11, after 1,447 s). It has no effect on any reported result, because that job was a timing test and is not used.

## 6. Files

- `src/check_witness.py`: witness checker.
- `src/bf.c`: brute force over geng output.
- `src/sat600.py`: encoder and driver (H, free and degseq modes, DRAT checking).
- `src/test_encodings.py`: gadget unit tests.
- `src/count_check.c`: geng completeness check.
- `src/anneal.c`, `src/anneal_campaign.sh`: local search.
- `src/neighbourhood_graph6.py`: graph6 of a vertex neighbourhood, used for the positive control.
- `src/validate_small.sh`, `src/pipeline*.sh`, `src/summarize.py`: drivers.
- `logs/`: all run logs. JSONL files have one line per case: Δ, H, status, DRAT verdict and times. The large ones are gzipped.
- Versions: the main n = 16 run and the n ≤ 11 validation used `sat600.py` before two later additions. Those were the degseq mode and a fix to the cleanup path match, both additive. The controls and the degseq cross-check used the later version, which is the file in `src/`. The encoding (`build`) for H and free modes is identical in all versions.

## 7. Conclusion

- Witness: correct (16 vertices, 64 distinct edges, simple, every edge in 2 or 3 triangles).
- Upper bound: my own exhaustive SAT split finds no 16-vertex graph with ≥ 65 edges and every edge in 1..3 triangles. That is 10,526 cases, every one UNSAT with a drat-trim-verified DRAT proof. The split's completeness argument is given in §3.2, and its neighbourhood lists were checked by labelled counting.
- All seven control values are reproduced exactly, both directions. The method also agrees with brute force for all n ≤ 11.
- Local search (about 1.1·10^10 moves at m = 65 and 66) found nothing better than 64.
- Definition: matches Formal Conjectures' e(n,r) = M_{r−1}(n) + 1. One wording slip in claims.md ("with m edges" should be "with at least m edges") does not affect the value.

VERDICT: NO REFUTATION FOUND
