# Erdős #983: exact values of M_r(n) — first program and independent checker

Written by an AI (Claude, Anthropic) on 2026-12-28. No human has reviewed it.

## Quantity computed

For n ≥ 2 and r ≥ 0, M_r(n) is the largest |A| with A ⊆ {1, …, n} such that no set of at most r
primes covers more than r elements of A. A set S of primes covers a if every prime factor of a is
in S (1 is covered by every S). Then, for π(n) < k ≤ n,

    f(k, n) = min{ r ≥ 0 : M_r(n) < k }.

Rows are computed for r = 0, 1, 2, … and stop at the first r with M_r(n) ≤ π(n); that row gives
f(k, n) for every π(n) < k ≤ n. r = 0 is part of the row: M_0(n) = n − 1 (the empty set of primes
covers only 1), which gives f(n, n) = 0 and matters for n = 2, 3 (A400042 starts with 0, 0).

## Files

| file | what |
|---|---|
| `solver.cpp` | first program: counterexample-guided cuts + CaDiCaL (library) |
| `check983.py` | standalone checker (Python 3, no third-party modules), shares no code with the solver |
| `controls.py` | the controls that must make the checker fail, each for its own reason |
| `validate_witness_methods.py` | cross-validation of the checker's two witness methods |
| `compare983.py` | rows → f table, comparison with Balsa's CSV, OEIS A400042 and the closed formula R(n) |
| `row.sh`, `run.sh` | batch pipeline (solve a row, then check every file of the row), resumable |
| `measure.sh` | timing driver used for the measurements below |
| `../data/oeis/` | A400042, n = 2..28: the entry from the OEIS data repository and its terms one per line (`b400042.txt`) |
| `../data/claims.tar.xz` | `out/`, one claim per (n, r) (`nNNN_rRR.txt`), and `check/`, the checker report for each claim |
| `../logs/` | `compare.txt` (M rows and comparisons), `f_table.txt` (all f(k,n)), `check_summary.txt`, controls logs |

## Solver (`solver.cpp`)

Build: `g++ -O2 -std=c++20 -I$CADICAL/src solver.cpp $CADICAL/build/libcadical.a -o bin/solver`.
Use: `bin/solver one N R OUTDIR` or `bin/solver row N OUTDIR` (skips claims already present).

Model. One Boolean variable per element m ≤ n with at most r distinct prime factors. Elements with
more than r prime factors are never covered and are always in A (counted as a constant). The size
constraint "|A| ≥ K" is one sequential counter over all variables, queried through an assumption
literal, so K can grow without rebuilding. Each cut is a set S of exactly r primes ≤ n and adds
"at most r of the elements whose prime factors lie in S" (Sinz sequential counter).

Loop. Solve for |A| ≥ K. If SAT, read A and run the oracle: a branch-and-bound search for the set
of at most r primes covering the most elements of A (bound: for each undecided prime, the share
w_T/|T∖S| of every still-reachable support T; sum of the best remaining ones). If some set covers
more than r, add it as a cut (padded to exactly r primes, greedily choosing primes that cover the
most further elements), together with up to 7 more violated sets found after removing the
elements already covered; otherwise A is valid, the lower bound becomes |A| and K = |A| + 1. When
the solver returns UNSAT for K, M_r(n) = K − 1, the last valid A is the witness and all cuts added
so far are the certificate. The witness is re-checked in C++ by enumerating every r-subset of the
relevant primes.

Constraints that are not cuts (each preserves the existence of a valid A of any given size; the full proof is the lemma in the main README):

0. *Many prime factors.* Elements with more than r prime factors are never covered, so they are always in A.

1. *Same support.* Elements with the same set of prime factors are interchangeable, so each such
   class is filled from its smallest element upwards (m_{j+1} ∈ A ⇒ m_j ∈ A).
2. *Strict inclusion.* If supp(b) ⊊ supp(a), b ∈ A and a ∉ A, then A − b + a is still valid (every
   set that covers a also covers b) and Σ|supp| grows, so some valid A of each size has
   b ∈ A ⇒ a ∈ A for all such pairs.
3. *Interchangeable primes.* For primes p, q > √n with ⌊n/p⌋ = ⌊n/q⌋, the map p·u ↔ q·u is a
   bijection of {1, …, n} that swaps p and q in every support, so valid sets go to valid sets of
   the same size; within each such group, the vectors (x_{T∪{p}})_T of class counts (T ordered by
   its least cofactor u) are put in non-increasing lexicographic order.

Applying 0, then 2, then 3 (it permutes supports and keeps inclusions), then 1 (it keeps class counts)
turns any valid A into one that satisfies all four with the same size. The checker compares the rows of
3 element by element; once 1 holds, each class block is filled from the front, so that order equals
the order of class counts.

Constraint 2 is what makes n = 100 cheap: without it, n = 100, r = 9 took 504 s; with it, 10 s.
The 50 values for n ∈ {40, 60, 70, 80, 90, 100} computed both ways (n = 90 without it stopped at r = 7) agree.

Output (`out/nNNN_rRR.txt`): `n`, `r`, `pi`, `M`, `witness …`, `cuts K`, then K lines `cut p1 … pr`,
and a `stats` line. Options: `--no-sbp`, `--no-dominance`, `--cuts-per-round K`,
`--minimize SECONDS` (deletion-based minimization of the cut list), `--verbose`, `--dump CNF`.

## Checker (`check983.py`)

`python3 -I check983.py [--workdir DIR] [--proof FILE] [--keep] CLAIM…` prints `PASS …` or
`FAIL <code> <reason>` per claim and exits 1 if any failed. It does, from the claim alone:

1. *Witness.* Distinct elements of {1, …, n}, exactly M of them. Prime factors by trial division.
   Maximum number of elements covered by a set of at most r primes, computed two ways and compared:
   (a) every subset of size min(r, #relevant) of the relevant primes (those dividing an element of A
   with at most r prime factors), used when there are at most 3·10^6 such subsets (all n ≤ 100);
   (b) every union of supports of elements of A of size ≤ r, with primes that only occur as {p}
   added greedily by count (exact: any S covers the same elements as the union of the supports it
   covers, and those primes contribute independently). The maximum must be ≤ r.
2. *Cuts.* Each must be exactly r distinct primes ≤ n.
3. *Refutation of size M + 1.* Own CNF: variable m for each element m ≤ n; units for elements with
   more than r prime factors; same-support order (1 above); for every pair with
   supp(b) ⊊ supp(a) the clause ¬b ∨ a (2 above, written element by element); the lexicographic
   order of 3 above with its own encoding; one Sinz "at most r" per cut over the elements it covers;
   "at least M + 1" as "at most n − M − 1" of the negated variables. The three symmetry and
   dominance constraints are justified as in the solver section: together they keep the formula
   satisfiable whenever some valid A of size M + 1 exists, because every cut is a true constraint.
   CaDiCaL (`cadical`, 1.7.3) must answer UNSAT and write a DRAT proof; `drat-trim` must print
   exactly `s VERIFIED`. With `--proof FILE`, the given proof is checked instead.

So a PASS means M_r(n) ≥ M (witness) and M_r(n) ≤ M (DRAT-checked refutation).

## Controls (`controls.py`, log in `logs/controls_n080_r07.txt`)

On the claim n = 80, r = 7 (M = 23, 36 cuts), every control failed for the expected reason and the
intact claim passed:

| control | checker verdict |
|---|---|
| intact claim | PASS |
| one more element, M unchanged | `witness-size` |
| one more element, M + 1 claimed | `witness-violated` (2,3,5,7,11,13,23 cover 8) |
| 79 swapped for 1, same size | `witness-violated` |
| M − 1 claimed as maximum | `cnf-satisfiable` |
| a cut with a composite (4) | `cut-invalid` |
| a cut with r + 1 primes / r − 1 primes / a prime > n | `cut-invalid` |
| each cut removed in turn | 1 of 36 cuts is needed (`cnf-satisfiable`); with the other 35, still PASS |
| saved proof re-checked | PASS |
| a proof holding only the empty clause | `proof-rejected` (`s NOT VERIFIED`) |

The same controls also passed on n = 60, r = 5 and n = 30, r = 3. (An earlier control, a proof truncated to half, was dropped: on some claims the first half already holds a complete refutation.) `validate_witness_methods.py`: both witness methods
give the same maximum on all 693 claims and on 10 620 random sets (7 430 of them violating).

## Results for 2 ≤ n ≤ 140

All 1,093 claims (every row r = 0..R for n = 2..140) passed the checker (reports in `check/`, summary in
`../logs/check_summary.txt`). The reports for n ≤ 100 were made before witness method (b) was added; the
referee re-ran the current checker on all 893 claims with n ≤ 120, and all pass. Rows 121..140 were checked
with the current checker.

Rows M_0(n), M_1(n), … are in `../logs/compare.txt` and every f(k, n), π(n) < k ≤ n, in
`../logs/f_table.txt`. Examples:

    n  π | M_0  M_1  M_2  M_3  M_4  M_5  M_6  M_7  M_8  M_9
    40 12 | 39 32 24 17 15 13 12
    60 17 | 59 51 37 26 23 19 18 17
    80 22 | 79 70 51 37 31 25 24 23 22
    100 25 | 99 89 65 45 38 31 29 27 26 25
    120 30 | 119 109 81 57 47 38 36 33 32 30
    140 34 | 139 126 95 67 55 43 41 38 37 34

Comparisons:

- Balsa's `table983.csv` (f(π+1..π+4, n), 12 ≤ n ≤ 80): all 276 values agree. Its R(n) column says 4
  at n = 22, 23, 24, but the formula it stands for gives 5 there (Balsa's README says so too, so the
  CSV column is stale).
- OEIS A400042 (n = 2..28): all 27 terms agree.
- f(π(n)+1, n) = R(n) = min(2s+1, min_{1≤i≤s} (π(n/p_i)+i−1)), s = π(√n), for every 4 ≤ n ≤ 140;
  at n = 2, 3, f = 0 (k = n) while R = 1.
- The second program: all 954 pairs (n, r) with r ≥ 1 and n ≤ 140 agree (`../logs/compare_programs.txt`).

## Timing (one core per process, at low priority on a shared 28-core machine)

Solver / checker seconds per (n, r) (checker in whole seconds):

    n=40 : r0..r6 all < 0.03 / ≤ 1
    n=60 : r5 0.08/0  r6 0.19/0  r7 0.21/1
    n=70 : r5 0.25/1  r6 0.52/1  r7 0.77/1
    n=80 : r5 0.29/0  r6 0.52/1  r7 0.94/2  r8 1.10/3
    n=90 : r5 0.69/0  r6 1.04/2  r7 2.31/4  r8 4.10/10
    n=100: r5 1.77/1  r6 4.47/3  r7 4.94/8  r8 10.0/20  r9 10.0/32
    n=120: r5 1.9     r6 7.5/9   r7 24/44   r8 36/65    r9 138/263
    n=150: r5 9.9     r6 43      r7 214     r8 557      r9 > 590 (not finished), r10 needed

Whole table: to 80, 37 s of solving and about 2 min of checking; to 100, 324 s and about 12 min
(1 035 CPU-s); it ran in 548 s wall with 2 processes, so about 3 to 4 min with 6 workers (the
longest single row, n ≈ 100, takes about 2 min). Rows 121..140 took about 3.1 CPU-hours of solving; checking all 1,093 claims took about 9 CPU-hours.
n near 150 needs hours per row.

## Batch run

`run.sh` compiles the solver, then runs `row.sh` for n = NMAX down to NMIN with WORKERS processes
(defaults 6, 2, 120), each row solved then checked; finished claims and checks are skipped, so
it resumes after a cut. Then it writes `logs/compare.txt`, `logs/f_table.txt` and
`logs/check_summary.txt`. Paths: `CADICAL_DIR` (required: a CaDiCaL source tree built with `./configure && make`), `DRAT_TRIM` (default `drat-trim` on the PATH).
