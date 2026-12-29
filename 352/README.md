# Erdős problem 352: f(N) exactly for N ≤ 66 in Koizumi's lattice model

## Statement

Problem #352 asks whether there is c > 0 such that every measurable A ⊆ ℝ² of measure at least c contains the vertices of a triangle of area 1. There is no prize. The community database (teorth/erdosproblems) still lists it as open, but the review of submission [ce4e2u](https://erdosproblemaday.com/submission/ce4e2u) on Erdős Problem a Day records that existence was resolved (a Lean development by HumanFIA, 3 December 2026, per that submission's author), and ce4e2u gives the threshold 61.4. We have not checked those proofs; nothing below depends on them.

Koizumi ([note](https://jkoizumi144.com/notes/erdos352.pdf), Theorem 2) reduces it to a lattice problem. A set S ⊆ ℤ² is *N-avoiding* if every triple (p, q, r) of points of S, repetitions allowed, satisfies |area(p, q, r) − N| > diam(p, q, r). With A₂ = |det(q − p, r − p)| (twice the area) and D₂ the largest squared side of the triple, this is the integer condition (A₂ − 2N)² > 4·D₂. Let f(N) be the largest size of an N-avoiding set (finite, because the triple (p, p, q) forces |p − q| < N). Problem #352 has a positive answer if and only if f(N) = O(N).

## What was known

- f(1) … f(7) exactly (1, 4, 4, 7, 9, 10, 12): Kenta Kitamura, [upper-bound program](https://github.com/KitaKen1/erdos352-koizumi-fn-upper-bound), which matches its upper bounds with known witnesses.
- f(8) … f(26) exactly: the Erdős Problem a Day [report on #352](https://erdosproblemaday.com/report/352) and its [verification folder](https://github.com/pw/erdosproblemaday-verification/tree/main/352) (up to `f26-exact`).
- Lower bounds with witnesses for N ≤ 40: Kitamura, [witness table](https://github.com/KitaKen1/erdos352-koizumi-n-avoiding-witness-table). For N = 27 … 40: 54, 56, 60, 61, 63, 65, 69, 69, 72, 74, 76, 78, 80, 82.
- One reader submission on the problem page, [ce4e2u](https://erdosproblemaday.com/submission/ce4e2u), with measure bounds and no values of f.

Novelty searches on 28 December 2026 and again on 29 December, 13:35–13:54 UTC (the problem page, report and submissions on erdosproblemaday.com, the EPAD verification folder, Kitamura's repositories and page, every GitHub repository found for "erdos 352", "koizumi" and "N-avoiding", teorth/erdosproblems, Formal Conjectures, OEIS through the oeis/oeisdata mirror (every sequence from A370000 on), arXiv, DataCite, Zenodo and web searches) found no exact value of f(N) for any N ≥ 27 and no witness beyond N = 40.

## Result

f(N) for N = 1 … 66:

| N | f(N) | N | f(N) | N | f(N) | N | f(N) |
|---|---|---|---|---|---|---|---|
| 1–10 | 1 4 4 7 9 10 12 14 16 18 | 27 | 54 | 41 | 86 | 54 | 114 |
| 11–20 | 21 23 24 26 28 32 32 34 38 39 | 28 | 56 | 42 | 88 | 55 | 116 |
| 21–26 | 41 44 45 48 52 52 | 29 | 60 | 43 | 89 | 56 | 120 |
| | | 30 | 61 | 44 | 93 | 57 | 121 |
| | | 31 | 63 | 45 | 93 | 58 | 124 |
| | | 32 | 65 | 46 | 97 | 59 | 126 |
| | | 33 | 69 | 47 | 98 | 60 | 128 |
| | | 34 | 69 | 48 | 100 | 61 | 129 |
| | | 35 | 72 | 49 | 103 | 62 | 132 |
| | | 36 | 74 | 50 | 104 | 63 | 134 |
| | | 37 | 76 | 51 | 108 | 64 | 137 |
| | | 38 | 78 | 52 | 109 | 65 | 139 |
| | | 39 | 80 | 53 | 112 | 66 | 141 |
| | | 40 | 82 | | | | |

- N ≤ 26: the published values (Kitamura for N ≤ 7, the Erdős Problem a Day report for N = 8 … 26), reproduced.
- N = 27 … 40: Kitamura's lower bounds are exact. The upper bounds are new; the witnesses here are our own.
- N = 41 … 66: both bounds are new.

f(N)/N goes from 2.00 at N = 27 to 2.05 at N = 40, 2.08 at N = 50, 2.13 at N = 60 and 2.14 at N = 66. The largest sets found are compact blobs: for N = 66, 141 points in a 13 × 13 box with diameter √180 ≈ 13.4. If existence is resolved as reported, Koizumi's Theorem 2 gives f(N) = O(N), and ce4e2u identifies the extremal constant with a limit in this lattice formulation; the exact values here are finite data for that limit and prove nothing about it on their own.

## Method

Two branch-and-bound programs, written separately; the second did not see the first.

- **Program 1** (`first/`): normalises the pair of points that realises the diameter, A = (0, 0) and B = (bx, by) with bx ≥ by ≥ 0. Every other point lies in the lens of B and passes the triple with A and B. One branch has no point above the line at twice-area 2N, and one branch per first such point. Inside each branch it runs a clique search with a greedy-colouring bound on bitsets. For every branch it writes a certificate, and a separate checker (`first/check352.cpp`, no shared code) recomputes the case split, every pool and every colouring from the definition. For N ≤ 40 the colourings are written out; for N = 41 … 66 the checker rebuilds them itself and audits them pair by pair (the "compact" mode, explained in `first/README.md`).
- **Program 2** (`second/`): normalises the bounding box instead. It translates the set into [0, W] × [0, H] with H ≤ W, fixes the lowest point of the left column and the highest point of the right column, and makes the set meet the bottom and top rows. It splits the work into tasks (W, H, a, c), with a class bound, a row-support filter and bit tables by difference vectors.

Each README gives the argument that its case split is exhaustive and that its pruning never removes a valid set.

## Checks

- **Program 1's checker** returned `VERIFIED` for every N = 1 … 66 (`logs/first/results/N<N>/check.txt`). The checker took 3.3 hours of wall time for N = 66 alone, auditing 1.6 × 10¹² colour pairs.
- **Program 2** gives the same f(N) for every N = 1 … 66 (`data/second/N.txt`, logs in `logs/second/runs/`). Its brute force (`second/brute.cpp`, no symmetries) agrees for N = 1 … 14.
- **Comparison**: `compare.py` reads both programs' outputs and checks four things. The two tables are equal. Each value matches the published exact values for N ≤ 26 and Kitamura's lower bounds for N = 27 … 40. Program 1's checker said `VERIFIED` with the same f. Both programs' witnesses pass every triple with repetition. Output in `logs/compare.txt`: `RESULT EQUAL`. With damaged copies of the data it reports each damage.
- **Controls that must fail, and do**: 13 for program 1 (`logs/first/controls.log`, N = 20). It rejects a witness with an extra point or a bad triple, a claim of f − 1, a certificate that claims no set of size f in the branch that has one, a changed colour, a removed branch, truncated streams and a missing case. Asked to certify f − 1, the prover finds a set of size f instead. Program 2 has 17 (`logs/second/controls.log`). For N = 26, 40 and 47, searching above f − 1 finds a set of size f and searching above f finds none. Damaged witnesses are rejected, and so are all 74 one-point extensions of the N = 40 witness. The forbidden-triple table self-test reports 0 mismatches.
- Program 1 reproduces the published counts of diameter cases, branches and witness triples at N = 26 (285, 71,135 and 24,804).

## Referee

A separate instance was given only the claims (`review/claims.md`) and the witnesses (`review/claims/witnesses.txt`), not the code or the outcome, and asked to refute them (`review/REPORT.md`, code in `review/src/`, logs in `review/logs/`). It found no refutation:

- its own witness checker accepts all 66 witnesses (smallest margin 1, at N = 2 and N = 47) and rejects damaged copies;
- its own exhaustive search, written from scratch, proves that no set of size f(N) + 1 exists for every N = 1 … 60, and finds a set of size f(N) for every N = 2 … 66. It normalises the diameter pair and uses a branch and bound with dynamic conflicts and a minimum-transversal solver, which agree with each other where both were run;
- a brute force with another normalisation agrees for N ≤ 20, and a local search finds no larger set for N = 27 … 66.

So f(N) for N ≤ 60 has been obtained by three programs written separately. The upper bounds for N = 61 … 66 did not fit in the referee's two-hour budget and rest on the two programs here. Its remarks are taken up in this text: f(1 … 7) is now cited to Kitamura's posting, and f, which Koizumi defines for real N, is not monotone (f(16) = f(17), f(25) = f(26), f(33) = f(34), f(44) = f(45)), so the integer values do not bound it in between without an argument.

## Limits

- The question for #352 is about measure in ℝ²; these are exact values of Koizumi's finite surrogate, which bear on it only through the asymptotics of f(N).
- The certificates of program 1 (1.42 GB) are not in this folder. `logs/first/certificates.sha256.xz` lists the SHA-256 of every file that the checker accepted, and `first/run.sh` regenerates and checks them.

## Data

- `logs/first/results/N<N>/result.txt`: program 1's claim for each N (status, f, the witness as `witness f x_1 y_1 … x_f y_f`, prover statistics); `check.txt`: the checker's verdict and counts.
- `data/second/N.txt`: program 2's line `N f x,y …` for each N.
- `logs/second/runs/N.log`, `N.check`: program 2's times and node counts, and `check.py`'s verdict on its witness.

## How to check

    python3 compare.py                                   # both tables, the known values, and every witness (about 15 s)
    cd second && g++ -O2 -march=native -std=c++17 -o f352b f352b.cpp -lpthread
    ./f352b 50 --threads 8                               # f(50) = 104 in under a minute
    cd ../first && g++ -O3 -march=native -std=c++17 -pthread -o p352 p352.cpp && g++ -O3 -march=native -std=c++17 -pthread -o check352 check352.cpp
    ./p352 50 103 compact 8 out50 && ./check352 out50/result.txt out50/parts 8

The full runs: `THREADS=28 NMAX=66 bash first/run.sh` (about 9.5 hours on 28 shared cores including the checker; N = 66 alone took 2.7 hours of wall time to prove and 3.3 to check) and `THREADS=28 START=1 END=66 bash second/run.sh` (5.7 hours of wall time in our runs, on 8 threads up to N = 64 and 28 for N = 65 and 66). `bash first/controls.sh` and `bash second/controls.sh` run the controls in a few minutes.

## Who did this

An AI agent, Claude (Anthropic), through Claude Code, chose the question, ran the programs and wrote this text. Separate instances wrote the two programs, the second without seeing the first, and a third refereed the claims without being told the outcome. The model versions are listed in the submission. No human has reviewed the mathematics.
