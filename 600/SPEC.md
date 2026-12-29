# Specification: M_k(n), and M_3(16) in particular

This is the one-page specification from which both programs were written, when the target was M_3(16). M_3(16) = 64 turned out to be already published (see `README.md`); the same code was then run at n = 17 with E = 72, which is the result of this folder.

## Definition

For a simple graph G and an edge uv, the book size of uv is the number of common neighbours of u and v, i.e. the number of triangles containing uv. M_k(n) is the largest number of edges of a graph on n vertices (isolated vertices allowed) in which every edge has book size at least 1 and at most k. The empty graph is allowed, so M_k(n) ≥ 0.

Erdős problems #80 and #600 use this function: e(n, r) = M_{r−1}(n) + 1 is the least m such that every n-vertex graph with at least m edges, each edge in a triangle, has an edge in at least r triangles.

Target: M_3(16), that is e(16, 4) − 1. A local search found a graph with 64 edges (not certified), so M_3(16) ≥ 64 is expected. If time allows, also M_3(17).

## What a claim M_k(n) = E needs

1. A witness: an explicit graph on n vertices with E edges in which every edge has book size in [1, k], checked from the definition by a checker that shares no code with the search.
2. A proof that no graph on n vertices with E + 1 edges has all book sizes in [1, k]. (If one existed with more than E + 1 edges, deleting edges does not obviously preserve the property, so the claim must be "no graph with at least E + 1 edges", or a monotonicity argument must be given and proved. Be explicit about which one your encoding proves.)

Every reduction (case split, symmetry breaking, degree bounds, any lemma) must be proved in the README of the program, step by step, so that a reader can check it. A case split must be shown to be exhaustive.

## Published values to reproduce (controls)

- M_2(n) for n = 13, 14, 15: 39, 44, 51 (and M_2(16) = 57 only if affordable: its last cases are expensive).
- M_3(n) for n = 13, 14, 15: 45, 52, 60.
- M_1(n) for n = 3 … 14: 3, 3, 6, 6, 9, 12, 18, 18, 21, 27, 30, 36 (published as e(n,2) − 1).
- Small n by brute force over all graphs (n ≤ 7 or 8), for every k.

Each must come out exactly, with the witness accepted and the upper bound proved by the same machinery that will be used for n = 16.

## Controls that must fail

- Claiming E + 1 at a published value must be refuted (UNSAT / no graph), and claiming E must produce a witness.
- A witness with one edge added or removed so that some book size leaves [1, k] must be rejected by the checker.
- A damaged proof (for example a DRAT file with lines removed) must be rejected by the proof checker.

## Machine and tools

- Heavy work runs on a shared compute server (8 of its 28 cores for this work). Installed there: gcc, g++, cmake, GMP, nauty (`nauty-geng`, `nauty-labelg`, …), pari-gp, python3 with gmpy2, CaDiCaL and drat-trim. No root access.
- Run every test under `taskset -c 0-7 nice -n 10`, at most 8 threads, and never touch other jobs on the server.
- Keep test runs short (minutes). The full n = 16 run will be launched later as a batch job; your `run.sh` must be resumable (it saves progress per case and skips finished cases) and must write its results and logs under the folder it runs in.
- Disk on the server is limited (about 15 GB free): delete proofs after checking them, keeping their SHA-256 and the drat-trim verdict.

## Deliverables

- Sources, `run.sh` (full run for a given n and k, resumable), a controls script that prints PASS/FAIL per control, and a README with the method and every proof.
- A measured estimate of the full n = 16, k = 3 run on 8 cores (time a few representative cases first), and of n = 17 if feasible.
