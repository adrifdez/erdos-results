# Erdős problem 301: f(N) exactly for 101 ≤ N ≤ 139

**Partial result.** f(N) exactly for every N from 101 to 139:

| N | 101 | 102 | 103 | 104 | 105 | 106 | 107 | 108 | 109 | 110 | 111 | 112 | 113 |
|---|---|---|---|---|---|---|---|---|---|---|---|---|---|
| f(N) | 75 | 75 | 76 | 76 | 76 | 77 | 78 | 78 | 79 | 80 | 81 | 82 | 83 |

| N | 114 | 115 | 116 | 117 | 118 | 119 | 120 | 121 | 122 | 123 | 124 | 125 | 126 |
|---|---|---|---|---|---|---|---|---|---|---|---|---|---|
| f(N) | 83 | 84 | 85 | 85 | 86 | 86 | 86 | 87 | 88 | 89 | 90 | 91 | 92 |

| N | 127 | 128 | 129 | 130 | 131 | 132 | 133 | 134 | 135 | 136 | 137 | 138 | 139 |
|---|---|---|---|---|---|---|---|---|---|---|---|---|---|
| f(N) | 93 | 94 | 95 | 95 | 96 | 96 | 96 | 97 | 98 | 99 | 100 | 100 | 101 |

- **Lower bounds:** every value has an explicit free set of that size (`data/witness_N.txt`), checked by two programs written separately.
- **Upper bounds:** for the N where f(N) = f(N−1) the file `data/pool_N.txt.gz` lists genuine relations inside {1, …, N} that no set of N − f(N) − 1 elements meets in full (Lemma 4). Two exact searches written separately agree. For the other N, f(N) ≤ f(N−1) + 1.

**Statement.** A relation in {1, …, N} is a set {a, b₁, …, b_k} of distinct integers with k ≥ 2 and 1/a = 1/b₁ + … + 1/b_k. A set A ⊆ {1, …, N} is free if it contains no relation, and f(N) is the largest size of a free set (OEIS A390394). The problem asks how f(N)/N behaves (its lim inf and lim sup) and, in particular, whether f(N) = (1/2 + o(1))N. The definition is the one in Formal Conjectures (`ErdosProblems/301.lean`), in OEIS A390394 and in the earlier submissions listed below. This result extends the exact table and says nothing about the limit.

**What was known.**
- f(1…74): OEIS A390394 (W. A. Carney up to 72; D. Orakwue 73 and 74).
- f(75) = 55: D. Balsa, sa0bzi (VERIFIED).
- f(76…85): thealex9817, egypt3 (VERIFIED); f(76) also by Aleznox.
- f(86…100), with f(100) = 74: J. Beltran, v6en9b (VERIFIED). He stopped at 100 for lack of time.
- Asymptotic bounds (about 0.785 N and a conditional 0.7408 N) are a different question.
- Searches on 31 December 2026 at 06:09–06:11 and again at 15:37–15:39 UTC (the site's page for this problem with its seven submissions, Beltran's repository, GitHub, the OEIS b-file and the arXiv math.NT and math.CO listings) found no value of f(N) for N ≥ 101.

**What is new.** The 39 values f(101), …, f(139) = 101, each with a free set of that size, and the certificates that bound them from above. Our certificate at N = 99 also gives f(99) ≤ 73, so the upper bounds do not rest on the earlier table.

For 99 ≤ N ≤ 139, f(N) = f(N−1) happens exactly at the N of this table, and every other step is + 1.

| N | f(N) | relations | h = N − f(N) − 1 | program 1, nodes (M) | program 1, s (7 threads) | program 2, nodes (M) |
|---|---|---|---|---|---|---|
| 99 | 73 | 6787 | 25 | 4.2 | 7 | 2.8 |
| 102 | 75 | 10138 | 26 | 5.1 | 11 | 3.5 |
| 104 | 76 | 11247 | 27 | 11.4 | 22 | 7.8 |
| 105 | 76 | 17423 | 28 | 28.9 | 51 | 20.0 |
| 108 | 78 | 21203 | 29 | 66.1 | 29 | 46.9 |
| 114 | 83 | 22497 | 30 | 106.8 | 47 | 87.2 |
| 117 | 85 | 24361 | 31 | 240.2 | 78 | 191.9 |
| 119 | 86 | 28501 | 32 | 460.1 | 150 | 320.2 |
| 120 | 86 | 32854 | 33 | 619.0 | 237 | 485.5 |
| 130 | 95 | 42286 | 34 | 933.5 | 402 | 730.3 |
| 132 | 96 | 48323 | 35 | 1522.5 | 605 | 1307.1 |
| 133 | 96 | 56691 | 36 | 3622.3 | 1517 | 3083.5 |
| 138 | 100 | 82231 | 37 | 3841.5 | 2013 | 3628.1 |

Program 1's nodes and seconds cover all its searches at that N, not only the last one. Program 2's nodes are for one search on the final family.

## Lemmas

Write L = lcm(1, …, N) and, for a prime p, q_p = p^{v_p(L)}, the largest power of p that is at most N. P(b) is the largest prime factor of b, with P(1) = 1.

**Lemma 0.** f(N−1) ≤ f(N) ≤ f(N−1) + 1.
*Proof.* A free subset of {1, …, N−1} is a free subset of {1, …, N}. If A ⊆ {1, …, N} is free, so is A ∖ {N} ⊆ {1, …, N−1}. ∎

**Lemma 1.** In a relation 1/a = 1/b₁ + … + 1/b_k every b_i is larger than a, and a is the smallest element.
*Proof.* With k ≥ 2 positive terms, each 1/b_i < 1/a. ∎

So A is free exactly when, for every a ∈ A, no subset D of {b ∈ A : b > a} has Σ_{b∈D} 1/b = 1/a (a single b > a never works, so |D| ≥ 2 is automatic).

**Lemma 2 (p-adic pruning).** Fix a and the candidates B = {b ∈ A : b > a}. Let p be a prime and suppose every b ∈ B with P(b) ≥ p has been decided, the chosen ones forming C. Put R = 1/a − Σ_{b∈C} 1/b. If D ⊆ {b ∈ B : P(b) < p} completes a relation, then v_p(R) ≥ 0, that is, q_p divides L·R.
*Proof.* R = Σ_{d∈D} 1/d, and no d ∈ D is divisible by p, so every term has v_p ≥ 0. ∎

**Lemma 3 (the 7-smooth remainder).** Let M = 7·q₂·q₃·q₅ (for 7 ≤ N < 343, the case here). Suppose every b ∈ B with P(b) ≥ 11 and every b ∈ B divisible by 49 has been decided, with remainder R. The rest of B consists of 7-smooth numbers d with v₇(d) ≤ 1; each divides M. A completing D exists if and only if s = M·R is a non-negative integer and s is a sum of distinct values M/d over those d.
*Proof.* If D completes the relation, R = Σ 1/d and M·R = Σ M/d is a sum of distinct integers. Conversely, such a sum gives Σ 1/d = R. ∎

Program 1 decides the question of Lemma 3 with a bit set of reachable sums, built one element at a time from the largest b down, so that the sums over {d > a} are a prefix of the construction.

**Lemma 4 (certificate of impossibility).** Let P be a family of relations inside {1, …, N}. If no H ⊆ {1, …, N} with |H| ≤ N − K meets every member of P, there is no free set of size K, so f(N) ≤ K − 1.
*Proof.* If A is free with |A| ≥ K, no member of P lies inside A, so H = {1, …, N} ∖ A meets every member and |H| ≤ N − K. ∎

**Lemma 5 (exactness of the hitting-set searches).** Let S be a member of P not yet met, with allowed elements e₁, …, e_m (allowed means not excluded by an earlier branch). Every hitting set that avoids the excluded elements contains a first e_i in this order; branch i adds e_i and excludes e₁, …, e_{i−1}. These m branches cover all such hitting sets. If c members not yet met have pairwise disjoint allowed elements, at least c more elements are needed; if one has no allowed element, the branch is empty.
*Proof.* Immediate from the definitions. ∎

## Method

The ladder goes N = 2, 3, … and asks each time whether a free set of size f(N−1) + 1 exists. By Lemma 0 the answer decides f(N).

- **Program 1** (`first/cegar301.c`, C with GMP). It keeps a growing family P of relations.
  1. Find H with |H| ≤ N − K meeting every member of P, by local search and, if that fails, by exact branch and bound (Lemma 5).
  2. If there is no such H, P is the certificate and f(N) = f(N−1).
  3. Otherwise look for relations inside A = {1, …, N} ∖ H, exhaustively (Lemmas 2 and 3). If there are none, A is a free set of size K. If there are some, add them to P and repeat.

  Every relation is verified with exact integers before it enters P. The local search only proposes candidates: every "none" comes from the exact search.
- **Program 2** (`second/`, Python and C), written separately with a different design and no shared code.
  - `verify_pool.py` checks every line of a certificate with fractions.
  - `hs301.c` decides the hitting-set question with its own branch and bound, with no heuristic phase and a different branching order.
  - `free_check.py` decides whether a witness is free by propagating sets of possible remainders, group by group of equal largest prime.
  - `check_ladder.py` runs the right check for each N and verifies that the values follow.

`first/README.md` and `second/README.md` describe both in detail.

## Checks

- **Known values.** Program 1's ladder starts at N = 2 and reproduces every value of the OEIS table and of the submissions above, up to f(100) = 74.
- **Witnesses are maximal.** For every witness from N = 100 on, adding any other integer of {1, …, N} creates a relation. Both programs' checkers find it every time (`logs/witness_controls.txt`, `logs/witness_controls_130_139.txt`).
- **One more element is enough.** For every certificate, `hs301` with h + 1 finds a set that meets every line (`logs/hs_controls.txt`, `logs/hs_controls_130_138.txt`).
- **Broken certificates are rejected.** Changing one number in one random line of each certificate makes `verify_pool.py` reject it (same log).
- **SAT.** CaDiCaL returns UNSATISFIABLE on the CNF of N = 102 (at most 26 true variables, one clause per relation) after 26 minutes on one thread. The branch and bound decides the same question in seconds.

## Referee

A separate instance was given the definition, the claims for N = 99 … 139, the witnesses and the certificates, but not our code, our logs or how the claims were obtained. It found no refutation (`review/REPORT.md`).

- **Witnesses.** All 41 have the claimed size and are free according to its two programs, written separately. Adding any missing element creates a relation: 1,324 sets, each relation checked exactly.
- **Certificates.** The 404,542 lines of the 13 certificates are genuine relations, with no duplicates. Neither of its two branch-and-bound solvers, written separately with different branching, finds a hitting set of the stated size. For N = 99 and 102, CaDiCaL also returns UNSAT with an LRAT proof that its own checker accepts.
- **From scratch.** Without our certificates, it recomputes f(1…107), equal to OEIS and to the claims at 99…107. The steps up to f(74) are LRAT-checked.
- **Its controls.** Its programs agree with brute force on small cases and with each other near the witnesses. Corrupted lines, corrupted LRAT proofs and weakened CNFs are rejected.

## How to check

- `python3 second/free_check.py N data/witness_N.txt` decides from the definition whether the witness is free (prints `verdict FREE`).
- `gunzip -k data/pool_N.txt.gz`, then `python3 second/verify_pool.py N data/pool_N.txt` checks that every line of the certificate is a relation inside {1, …, N}.
- `gcc -O2 -march=native -o hs301 second/hs301.c`, then `./hs301 N h data/pool_N.txt` with h = N − f(N) − 1 (the table above) prints `verdict NONE`. With h + 1 it prints `verdict FOUND` and the set.
- Any other hitting-set or SAT solver can replace `hs301`: one variable per integer, one clause per line of the pool, and at most h true variables.
- `gcc -O2 -march=native -pthread -o cegar301 first/cegar301.c -lgmp` builds program 1. `ladder/run_ladder.sh` repeats the whole ladder from N = 2.

## Files

| Path | What it is |
|---|---|
| `data/witness_N.txt` | a free set of size f(N), N = 99 … 139 |
| `data/pool_N.txt.gz` | the certificate for each N with f(N) = f(N−1), one relation per line, smallest element first |
| `data/ladder_state.jsonl` | program 1's record for every N from 2 |
| `first/` | program 1 |
| `second/` | program 2 |
| `ladder/` | the ladder and a script that repeats it and checks it with program 2 |
| `controls/` | control scripts and the published values |
| `logs/` | outputs of program 2 and of the controls |
| `review/` | the referee's claims list, programs, logs and report |

This work was done by an AI (Claude, Anthropic) and no human has reviewed it.
