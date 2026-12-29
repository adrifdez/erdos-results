# N_{p,q}(m) by SAT with DRAT certificates (program 1)

A graph G is (p,q)-dense if every set of p vertices spans at least q edges. N_{p,q}(m) is the least n such that every (p,q)-dense graph on n vertices contains K_{m+1}. The property "(p,q)-dense and K_{m+1}-free" is closed under taking induced subgraphs, so if no such graph exists on N vertices then none exists on more, and

    N_{p,q}(m) = N   if and only if   there is a (p,q)-dense K_{m+1}-free graph on N - 1 vertices
                                       and there is none on N vertices.

Each reported value rests on exactly these two facts for that (p,q,m): a witness graph on N - 1 vertices, checked from the definition by `check667.py`, and a CaDiCaL refutation of the CNF for n = N, checked by drat-trim. No reported value depends on another reported value; bounds from other cells and from constructions only choose where the search starts.

## Files

- `cnf667.py`: CNF encoder, model decoder and graph6 writer/reader.
- `drive667.py`: search driver over (p,q) chains, resumable, at most `--jobs` solver or checker processes at a time.
- `check667.py`: independent checker. `witness p q m graph6` checks one graph from the definition; `construction p q m` prints the best complement of a disjoint union of cliques and 5-cycles; `run out logs` checks a finished run.
- `controls667.py`, `controls.sh`: controls that must pass, printing PASS/FAIL per control.
- `run.sh`: the full run.

## The CNF for (p, q, m, n)

Variables 1..C(n,2) are the edges x_{ij} of G, i < j, numbered row by row. Then:

1. Density. For every p-set S with edge variables e_1..e_k (k = C(p,2)), "at least q of e_1..e_k are true", with K = k - q:
   - `direct`: for every (K+1)-subset of the e_t, the clause "one of them is true". If fewer than q are true, at least K+1 are false and one clause fails; if at least q are true, at most K are false and every clause holds.
   - `seqtrue`: variables r_{i,j} with clauses r_{i,j} -> r_{i-1,j} v e_i and r_{i,j} -> r_{i-1,j} v r_{i-1,j-1} (missing r read as false, r_{i,0} as true) and the unit r_{k,q}. By induction on i, r_{i,j} forces at least j true among e_1..e_i, so the unit forces q; conversely r_{i,j} := [at least j of e_1..e_i are true] satisfies every clause.
   - `seqfalse`: Sinz's sequential counter for "at most K of the negations ¬e_t" (s_{i,j} is forced true when at least j of the first i edges are absent, and s_{i-1,K} with ¬e_i is forbidden).
   - `auto` (default): `direct` when it needs at most `--direct-limit` (300) clauses per p-set, else `seqfalse` when K + 1 <= 2q, else `seqtrue`. Measured on (5,4,4,17), (5,5,5,17) and (5,6,6,19): `direct` 227 s, 263 s, 22 s; `seqfalse` 327 s, 215 s, 54 s; `seqtrue` over 400 s on the first two. Without symmetry breaking none of (5,3,3,14), (5,4,4,17), (5,5,5,17), (5,6,6,19) finished in 400 s.
2. No K_{m+1}: for every (m+1)-set, the clause "one of its edges is absent".
3. Symmetry breaking (`--symmetry all`, default; `adjacent` uses only pairs j = i + 1; `none` omits it): for every pair i < j,

       (x_{ik})_{k not in {i,j}}  <=lex  (x_{jk})_{k not in {i,j}},   k increasing, 0 < 1,

   encoded with auxiliary "equal so far" variables e_t: clauses (¬e_{t-1} v ¬a_t v b_t), (¬e_{t-1} v ¬a_t v e_t), (¬e_{t-1} v b_t v e_t), with e_0 true. If a <=lex b, setting e_t := [a_1..a_t = b_1..b_t] satisfies them; if a >lex b with first difference at t, the clauses force e_1..e_{t-1} and the first clause fails at t.

### Why the symmetry breaking is sound

The density and clique conditions are invariant under relabelling the vertices, so it is enough to show that every labelled graph has a relabelling that satisfies all the lex constraints (for all pairs, hence also for adjacent pairs only).

Write A for the adjacency matrix (A[i][i] = 0) and w(A) for the binary string A[0][0..n-1] A[1][0..n-1] ... A[n-1][0..n-1]. Among the finitely many relabellings of a graph choose A with w(A) lexicographically least. Fix i < j, let τ be the transposition of i and j and B = τ(A), that is B[a][b] = A[τa][τb]. By the choice of A, w(A) <= w(B).

- Case 1: A[a][i] ≠ A[a][j] for some a < i; take the least such a. For every row r < i, B[r] is A[r] with the entries in columns i and j exchanged, so rows 0..a-1 of A and B agree, and row a first differs in column i, where B[a][i] = A[a][j]. From w(A) <= w(B), A[a][i] = 0 and A[a][j] = 1. In the sequences of the constraint, the entries for k < a are A[i][k] = A[k][i] = A[k][j] = A[j][k], equal by the choice of a, and at k = a the left one has A[i][a] = 0 and the right one A[j][a] = 1. The constraint holds strictly.
- Case 2: A[a][i] = A[a][j] for all a < i. Then rows 0..i-1 of A and B coincide. In row i, B[i][i] = A[j][j] = 0 = A[i][i], B[i][j] = A[j][i] = A[i][j], and B[i][k] = A[j][k] for k not in {i, j}. If (A[i][k]) and (A[j][k]) over k not in {i,j} are equal the constraint holds. Otherwise the first difference between w(A) and w(B) is in row i at the first such k where they differ, and w(A) <= w(B) gives A[i][k] = 0 < 1 = A[j][k]; the constraint holds.

So the formula with symmetry breaking is satisfiable exactly when the formula without it is, and a refutation of it proves that no (p,q)-dense K_{m+1}-free graph on n vertices exists. The controls check this on n = 6 by brute force: every isomorphism class of solutions keeps at least one member that satisfies the constraints.

## Search (`drive667.py`)

For each (p,q), m = 2, 3, ...: start at n0 = max(m + 1, c + 1, N(m-1) + 1 or N(m-1) if N(m-1) = p), where c is the order of the best complement of a disjoint union of cliques and 5-cycles. (If W is a witness for m - 1 with at least p vertices, W plus a universal vertex is a witness for m, so N(m) >= N(m-1) + 1 unless N(m-1) = p.) If n0 is SAT, go up until UNSAT; if n0 is UNSAT, go down until SAT. A SAT answer is decoded and checked from the definition; an UNSAT answer is accepted only after drat-trim prints `s VERIFIED` and exits 0. If the solver runs out of time at the SAT side just below a verified UNSAT, a fallback witness is tried (the construction or the previous witness with a universal vertex, cut to N - 1 vertices) and accepted only if the checker accepts it; `out/sources.txt` says which. The chain for (p,q) stops at the first cell that is not decided: solver limit, proof check limit, proof size limit (`--proof-max-mb`, the solver is stopped), CNF size limit (`--max-clauses`, `--max-literals`; for large m the clique clauses dominate) or the global deadline (`--deadline` seconds after the start no new solve begins, and solver and checker limits are cut to the time left, with at least 300 s for a check).

Every solve leaves `logs/cells/p{p}_q{q}_m{m}_n{n}.json` with status, times, CNF and proof sizes and SHA-256. A rerun reuses SAT/UNSAT records and retries undecided ones only if the limits were raised. Proofs up to `--keep-proof-mb` are kept gzipped in `out/certs/` with their CNF; larger ones are deleted after a successful check unless `KEEP_PROOFS=1`.

## Outputs

- `out/table.txt`: `p q m N count witness_graph6`, count `-`.
- `out/witnesses/p{p}_q{q}_m{m}.g6`: witness on N - 1 vertices and its source.
- `out/undecided.txt`: cells not decided, with the bounds found.
- `out/structure.txt` (from the checker): whether the witness is the complement of a disjoint union of cliques and C5s, the best such construction, and whether it reaches N - 1.
- `logs/times.tsv`, `logs/cells/`, `logs/checks/` (drat-trim output), `logs/drive.log`, `logs/check.log`, `logs/controls.log`.

## Controls (`controls.sh`)

- Validation: R(5,3) = 14, R(K5-e,K3) = 11, R(K6-e,K3) = 17, N_{4,3}(m) = 3m + 1 for m = 1..4, each with SAT at N - 1 and N - 2 and verified UNSAT at N.
- Flips: for the validation witnesses and for up to three witnesses per p from `out/table.txt`, the intact witness is accepted; adding the one missing edge of an (m+1)-set rejects it for a clique and not for density; deleting an edge of a p-set with exactly q edges rejects it for density and not for a clique. Witnesses without such a set (for example the complement of a perfect matching for q = C(p-1,2) + 1, where no single deletion can break density) are skipped, and at least three flips of each kind must have been tested.
- Proofs: the full R(5,3) n = 14 proof verifies, in binary and in text form. Cut proofs are rejected with drat-trim's "no conflict": the binary proof cut to half its bytes, the text proof cut to half its lines, and the empty proof. The expected outcome is established independently first: a small unit propagator in `controls667.py` shows that the formula plus every lemma left in the cut proof has no propagation conflict, so no checker may accept it (if half still propagates to a conflict the cut is halved again; dropping only the tail is not a valid negative control, because the lemmas after the last needed one may legitimately be missing). The n = 14 proof checked against the satisfiable n = 13 CNF is rejected.
- Unit clauses: for p = 4, q = 3, m = 2, n = 6 the only graphs are labellings of K_{3,3} (a triangle in the complement must be a whole component, and the other three vertices must form a triangle too), and the symmetry breaking keeps exactly the one with parts {0,1,2} and {3,4,5}. The controls check that the CNF with symmetry breaking has exactly that model, that without it has exactly the 10 labellings, that adding the unit x_{01} gives UNSAT with a verified proof with symmetry breaking and SAT with x_{01} true without it. For the R(5,3) witness on 13 vertices, the unit "edge e absent" for an edge e of the witness gives SAT without symmetry breaking (a relabelling moves a non-edge onto e), and the model passes the checker.
- Brute force on n = 6: for several (p,q,m), the set of models of the CNF projected on edges equals the set of labelled graphs satisfying the definition (without symmetry breaking when there are at most 400, and with it), for each of the three encodings.
- Fixed graphs on 10 to 12 vertices for p = 5, 6, 7: CNF plus units fixing every edge is SAT exactly when the checker accepts the graph, for each encoding.

## Choice of the default limits (measured 2026-12-28, 8 cores of a shared server)

At 300 s per solver call the 14 chains for p = 5 and 6 used about 7400 core-seconds and the 14 chains for p = 7 at 150 s about 3000; drat-trim took 0.5 to 3 times the solve time. Of eight cells at the frontier given 840 s, two finished ((5,6,7,22) in 157 s and (6,10,7,19) in 540 s) and six did not, so the frontier is steep. With `CELL_LIMIT=1200` and `CHECK_LIMIT=3600` the expected total is about 55000 core-seconds (each chain ends with one call that runs to the limit), about two hours on 8 cores; `DEADLINE=8400` bounds the driver to 2 h 20 min, after which the checker and the controls (about 2 minutes) run.

## Running

    CADICAL=/path/to/cadical DRAT_TRIM=/path/to/drat-trim bash run.sh

Environment: `PAIRS` (default `5:3-7,6:3-11,7:3-16`), `JOBS` (8), `CELL_LIMIT` seconds per solver call (1200), `CHECK_LIMIT` seconds per drat-trim call (3600), `DEADLINE` seconds (8400; 0 for none), `MAX_M` (40), `MAX_CLAUSES` (12000000), `MAX_LITERALS` (100000000), `PROOF_MAX_MB` (600), `KEEP_PROOF_MB` (20), `KEEP_PROOFS` (0). Running it again continues where it stopped: decided solves are reused, undecided ones are retried only with larger limits. The exit status is non-zero if the driver met an invalid model, a rejected proof or a crashed chain, if the checker failed, or if a control failed. The checker also fails if a table row lacks a verified UNSAT record with hashes at n = N, if its witness file differs, if a construction on N or more vertices exists, or if N decreases in m (or stays equal when the previous N is not p) or increases in q.
