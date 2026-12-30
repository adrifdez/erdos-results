# Program 1 for Erdős problem 1200: exact μ(N)

For an integer N ≥ 2, μ(N) is the least value of Σ_{p∈P} 1/p over the sets P of primes p ≤ N for which there are residues a_p (mod p), one per prime, such that every integer n with 1 ≤ n ≤ N satisfies n ≡ a_p (mod p) for some p ∈ P. If no set of primes ≤ N admits such a covering, μ(N) = ∞. This is the finite version of `erdos_1200` in Formal Conjectures with x = N + 1, the convention of the published tables.

The program computes μ(N) exactly, with one optimal set P and its residues, for 2 ≤ N ≤ 128.

## Files

| File | What it is |
|---|---|
| `mu1200.cpp` | The program (C++17, GMP only for printing fractions and parsing bounds). |
| `run.sh` | Builds, runs the controls, then the target range, one record per N, resumable. |
| `run.py` | Driver called by `run.sh`: one `mu1200 solve N` per N, checks each record with `check_witness.py` and appends it to the records file. |
| `check_witness.py` | Independent checker in plain Python with exact fractions. |
| `controls.py` | The controls, each with its expected result. |
| `published/` | The published tables used by the controls (data files only, copied from the repositories listed below). |
| `MEASURE.md` | Measured times and the estimate for the target range. |
| `measure/` | Raw outputs of the timing runs and the log of a full control run with 2 threads. |

## How to run

```
THREADS=8 ./run.sh
```

Environment variables: `THREADS` (default 8), `FROM` and `TO` (default 101 and 126), `RECORDS` (default `results/records.jsonl`), `SKIP_CONTROLS=1` to resume the target without repeating the controls, `CHAIN=1` to use μ(N − 1) as a lower bound when N is composite (off by default; see Lemma 4).

`run.sh` compiles with `g++ -O3 -march=native`, runs `controls.py` (it stops if any control fails), then computes N = FROM…TO. Each N is appended to the records file with `fsync` as soon as it is finished and has passed the checker; a restarted run skips the N already present (after checking them again). Killing the run loses only the N in progress.

Single commands of the binary:

```
mu1200 solve N [--threads T] [--prev-set p,q,...] [--chain] [--heuristic-limit L]
mu1200 bound N a/b [--strict] [--threads T]     does any set with sum <= a/b (or < a/b) cover [1, N]?
mu1200 cover N p,q,... [--engine fast|plain|reference]   does this set cover [1, N]?
mu1200 count N a/b [--strict]                   number of maximal sets with sum <= a/b
mu1200 list N a/b [--strict]                    the maximal sets
mu1200 coverall N [--engine ...]                decision for every set of primes <= N (N <= 71)
mu1200 crosscheck N a/b [--strict] [--every K] [--threads T]   three engines on the maximal sets
mu1200 walk N WALKS SEED [--threads T]          three engines on random walks to the covering boundary
python3 check_witness.py results/records.jsonl
```

## Output

One JSON line per N. The fields that matter:

- `mu_num`, `mu_den`: μ(N) as a reduced fraction; `mu_decimal`: rounded half up to 12 decimals.
- `P`: an optimal set; `omitted`: the primes ≤ N not in it; `residues`: pairs `[p, a]` with 0 ≤ a < p such that every n in [1, N] has n ≡ a (mod p) for some pair.
- `U_initial_num`, `U_initial_den`, `U_initial_decimal`, `U_initial_source`: the first upper bound U and where it came from (always the sum of a covering found by the program and verified, see "The upper bound U").
- `passes`, `pass_log`: one entry per pass of the exhaustive stage: maximal sets enumerated, sets checked, whether a covering was found, nodes, times.
- `maximal_sets_final_pass`: the number of maximal sets with Σ 1/p < μ(N), all of which were checked and do not cover; `sets_checked`: all sets checked by the exhaustive passes.
- `wall_s`, `cpu_s`, `threads`, `nodes`, `max_nodes_per_set`.

## Method

### Exact arithmetic

Let M be the product of the primes ≤ N. Then 1/p = (M/p)/M, so every sum Σ_{p∈P} 1/p is s(P)/M with s(P) = Σ M/p an integer. All comparisons of sums are comparisons of these integers, held in 256-bit unsigned integers (M < 2^162 and Σ_{p≤N} M/p < 2^163 for N ≤ 128; every addition and multiplication checks for overflow and aborts if it happens). "Sum < U" is "s ≤ s(U) − 1". A bound a/b given on the command line becomes ⌊aM/b⌋ (minus one if `--strict` and b divides aM), computed with GMP. No floating point is used in any decision. Fractions are reduced with GMP's gcd only for printing.

### The upper bound U

The program tries, in increasing order of exact sum, the sets that omit at most two primes, or 2 and two more primes, plus the optimal set of N − 1 (and that set with N added when N is prime) if the driver supplies it. Each is searched with a node limit (20 000 nodes; no limit for the sets from N − 1). The first one for which a covering is found gives U. A search stopped by the node limit counts as "unknown" and is never used as "does not cover". The covering is verified. If none of these is found, the set of all primes ≤ N is searched without limit; if it does not cover, μ(N) = ∞ by Lemma 1.

### The exhaustive passes

Each pass takes the current U and

1. enumerates every set P of primes ≤ N that is maximal under inclusion among the sets with Σ 1/p < U (Lemma 3);
2. decides for each of them whether it covers [1, N] (the search below), largest sets first, on T threads;
3. if one covers, U becomes the least sum among the coverings found and a new pass starts; if none covers, μ(N) = U and the program stops (Lemma 2).

The program aborts if a pass that found no covering did not check every enumerated set.

### Deciding whether P covers [1, N]

Write x = n − 1, so the integers to cover are x ∈ {0, …, N − 1}, held as a 128-bit mask. For a prime p and 0 ≤ r < p, the class C_{p,r} = {x : x ≡ r (mod p)}; residue r for x corresponds to a = (r + 1) mod p for n.

The primes of P are taken from the smallest up, p_0 < p_1 < … < p_{m−1}. Three kinds: "count" primes with 3p < N, "bit" primes with 3p ≥ N (each class has at most 3 elements) and, among them, "large" primes with 2p ≥ N (at most 2 elements).

A search state is (k, U, F): the primes p_0 … p_{k−1} have been processed; each one is either fixed to a residue or "deferred" (the set F, W = |F|); U is the set of x not covered by the fixed ones. A completion of the state is a choice of residues for the deferred primes and for p_k … p_{m−1} such that every x ∈ U is covered and every deferred prime's class meets U in at most one element. P covers [1, N] if and only if the initial state (0, {0…N−1}, ∅) has a completion.

At a state the search does, in this order:

1. **Finish.** If |U| ≤ W + (m − k), it assigns each x ∈ U to a different prime among the deferred and unprocessed ones, with residue x mod p (Lemma 6), and returns the covering.
2. **Bound.** S = Σ_{j ≥ k} cap_j(U) − D, where cap_j(U) = max_r |U ∩ C_{p_j,r}| (Lemma 7) and D is the matching deficit of the large primes p_j with j ≥ max(k, first large) (Lemma 8). If |U| > W + S, there is no completion.
3. **Branch on p_k.** Let slack = W + S − |U|. For count and medium bit primes it tries every residue r with |U ∩ C_{p_k,r}| ≥ max(2, cap_k − slack), largest first; for large primes, every residue with 2 elements in U. Then, if some residue meets U in at most one element and (p_k is large or cap_k − slack ≤ 1), it tries deferring p_k: child (k + 1, U, F ∪ {p_k}). Each child is first tested with its own bound S.
4. **Symmetry.** While every fixed residue so far is its own mirror (C_{p,r} = N − 1 − C_{p,r}), U is symmetric and only residues r with r ≤ mirror(r) = (N − 1 − r) mod p are tried (Lemma 5).

Data structures: for count primes the program keeps |U ∩ C_{p,r}| for every residue and a histogram of these counts, updated incrementally as elements are covered and restored on backtracking, so cap_j is exact at every node. For bit primes, the classes with 3 or 2 elements in U are read off with shifts and ands of the 128-bit mask (U & U≫p & U≫2p and so on). The matching deficit uses Kuhn's augmenting-path algorithm on 128-bit adjacency masks. For the four smallest primes as first prime of P, the counts after removing each class of the first prime are precomputed once per N ("root tables").

Two slower engines are built in for the controls: `plain` (the same search with symmetry, matching deficit and root tables switched off) and `reference` (a separate, short search: branch on every residue of p_k with distinct nonempty intersection plus one empty one, prune only by |U| > Σ_{j≥k} cap_j(U) computed from scratch with popcounts, and finish when |U| ≤ m − k). The controls check that the three give the same decision.

## Completeness: the lemmas and their proofs

**Lemma 1 (monotonicity in P).** If P admits a covering of [1, N] and P ⊆ P′ ⊆ {primes ≤ N}, then P′ admits one.
*Proof.* Keep the residues of P and give the primes of P′ ∖ P any residue; the covered set can only grow. ∎

**Lemma 2 (maximal sets suffice; the passes are exact).** Let U be the sum of a set that admits a covering. If no set that is maximal under inclusion among the sets with Σ 1/p < U admits a covering, then μ(N) = U.
*Proof.* μ(N) ≤ U. Suppose some P with Σ_P 1/p < U covers. Add primes to P one at a time while the sum stays < U; since there are finitely many primes, this ends at a set P″ ⊇ P that is maximal among the sets with sum < U. By Lemma 1, P″ covers, a contradiction. So every covering set has sum ≥ U. ∎
Each pass either strictly lowers U (to the sum of a verified covering) or ends the computation under the hypothesis of Lemma 2. There are finitely many sets, so the passes end. The final U is the sum of a verified covering, and the optimal set reported is that covering's set.

**Lemma 3 (enumerating the maximal sets).** Let Q = (primes ≤ N) ∖ P and D = s(all) − K, where K is the largest allowed numerator (U − 1 for "sum < U"). P is maximal among the sets with s(P) ≤ K if and only if Q is minimal under inclusion among the sets with s(Q) ≥ D. The program lists every such Q exactly once.
*Proof.* s(P) ≤ K ⇔ s(Q) ≥ D, and adding a prime to P removes it from Q, so the first equivalence holds. The program builds Q by adding primes in increasing order (decreasing weight M/p), recursing while the partial sum is < D, recording Q at the first prime that brings the sum to ≥ D, and cutting a branch only when even adding every remaining prime cannot reach D. A recorded Q has s(Q) ≥ D and s(Q ∖ {q}) < D for its largest prime q, which has the smallest weight, so removing any element drops below D: Q is minimal. Conversely, if Q is minimal, every proper prefix of Q (in increasing order) is contained in Q ∖ {max Q}, whose sum is < D, so the recursion goes down along the prefixes of Q without recording or being cut, and records Q when its last prime is added. Distinct paths give distinct sets, so each Q appears once. (If s(all) ≤ K, the only maximal set is all primes.) ∎

**Lemma 4 (monotonicity in N; used only with `CHAIN=1`).** If N + 1 is not prime, μ(N + 1) ≥ μ(N).
*Proof.* The primes ≤ N + 1 are the primes ≤ N. A covering of [1, N + 1] covers [1, N] with the same primes. ∎
With `--chain`, the sets with sum < μ(N − 1) are skipped when N is composite, because they cannot cover. The default run does not use this, so each N is independent of the others (the optimal set of N − 1 is used only as one more candidate for U).

**Lemma 5 (reflection).** The map x ↦ N − 1 − x maps {0, …, N − 1} onto itself and C_{p,r} ∩ [0, N − 1] onto C_{p,r′} ∩ [0, N − 1] with r′ = (N − 1 − r) mod p. If a state is invariant (U = N − 1 − U and every fixed class so far is its own mirror), then the mirror image of a completion is a completion, so a completion that gives p_k the residue r exists if and only if one that gives it r′ exists, and |U ∩ C_{p_k,r}| = |U ∩ C_{p_k,r′}|.
*Proof.* x ≡ r ⇔ N − 1 − x ≡ N − 1 − r (mod p). Reflection preserves U, the fixed classes, and the number of elements of U in any class, so it preserves the conditions of a completion. ∎
Hence trying only r ≤ r′ loses nothing: the branch r′ has the same count, so it passes the same tests. After a fixed residue that is not its own mirror the search stops using symmetry in that subtree. Deferring keeps U and the fixed classes, so it keeps invariance.

**Lemma 6 (finish).** Any prime covers any single x (residue x mod p). So if |U| ≤ W + (m − k), the deferred and unprocessed primes can be given distinct elements of U, which yields a completion (a deferred prime then meets U in exactly one element).

**Lemma 7 (counting bound).** For any residues of a set R of primes, |U ∩ ⋃_{p∈R} C_{p,a_p}| ≤ Σ_{p∈R} cap_p(U).
*Proof.* Union bound and the definition of cap. ∎
A completion covers U with the deferred primes, which contribute at most W elements of U, and the unprocessed ones; so a state with |U| > W + S has no completion, provided S bounds what the unprocessed primes can cover.

**Lemma 8 (matching bound for large primes).** Let L be a set of primes q with 2q ≥ N. For q ∈ L let A_q = {x : x ∈ U and x + q ∈ U} and L′ = {q ∈ L : A_q ≠ ∅}. Let ν_low be the size of a maximum matching in the bipartite graph joining q ∈ L′ to the elements of A_q, and ν_high the same for the elements x + q, x ∈ A_q. Then for any residues, |U ∩ ⋃_{q∈L} C_{q,a_q}| ≤ |L| + min(ν_low, ν_high) = Σ_{q∈L} cap_q(U) − (|L′| − min(ν_low, ν_high)).
*Proof.* Since 2q ≥ N, each class meets [0, N − 1] in at most two elements, {r, r + q}. Let T be the primes whose class meets U in two elements; for q ∈ T this pair is {x_q, x_q + q} with x_q ∈ A_q. The other primes contribute at most one element each, |L| − |T| in all. The lows {x_q : q ∈ T} are distinct points of the graph, and choosing one q for each gives a matching, so their number is at most min(|T|, ν_low); likewise the highs number at most min(|T|, ν_high). Hence the union has at most |L| − |T| + max + min ≤ |L| − |T| + |T| + min(ν_low, ν_high) elements. Finally cap_q(U) = 2 for q ∈ L′ and 1 for q ∈ L ∖ L′ (when U ≠ ∅). ∎
Adding Lemma 7 for the other primes, S = Σ_{j≥k} cap_j(U) − D, with D = |L′| − min(ν_low, ν_high) for L = the large primes p_j, j ≥ max(k, first large), bounds what the unprocessed primes can cover. The program computes maximum matchings exactly (an under-estimate of ν would be unsafe, an over-estimate only weaker).

**Lemma 9 (thresholds).** Suppose a state with |U| > W + (m − k) has a completion in which p_k gets residue r, and c = |U ∩ C_{p_k,r}|. If p_k is a count or medium bit prime, c ≥ cap_k − slack.
*Proof.* For such k, k < first large, so the deficit D in S concerns exactly the same large primes as the bound for the primes after p_k; therefore S − cap_k bounds what p_{k+1} … p_{m−1} can cover in U. In the completion |U| ≤ W + c + (S − cap_k), that is c ≥ |U| − W − S + cap_k = cap_k − slack. ∎
(For large primes no threshold is used: all residues with two elements are tried.)

**Theorem (the search is exact).** The search returns a covering if and only if P covers [1, N].
*Proof.* Soundness: a returned covering is built from fixed residues and Lemma 6, and it is verified element by element before it is accepted (the program aborts otherwise); `check_witness.py` verifies it again.
Completeness, by induction on m − k: if a state has a completion, the search from it returns one. If |U| ≤ W + (m − k), step 1 succeeds. Otherwise the completion shows |U| ≤ W + S (Lemmas 7, 8), so step 2 does not cut. Let r be p_k's residue in the completion and c = |U ∩ C_{p_k,r}|.
- If c ≥ 2: by Lemma 9 (or because large primes try every pair), residue r is generated, or r′ is when symmetry applies (Lemma 5, then follow the mirrored completion). The child (k + 1, U ∖ C, F) has the same completion, so its own bound does not cut it, and by induction it succeeds.
- If c ≤ 1: the residue r meets U in at most one element, so a residue with count ≤ 1 exists; and |U| ≤ W + c + (S − cap_k) ≤ W + 1 + S − cap_k, i.e. cap_k − slack ≤ 1 (for count and medium primes; large primes skip this test). So the deferral child (k + 1, U, F ∪ {p_k}) is generated. The same residues are a completion of it, since p_k meets U in at most one element. By induction it succeeds.
The incremental counts, the histograms and the root tables are exact caches of |U ∩ C_{p,r}|, so the bounds used are exactly those of the lemmas. ∎

**Why every set that needs checking is checked.** By Lemma 2 it suffices to decide all maximal sets with sum < U for the final U; by Lemma 3 they are all enumerated; the final pass decides every one of them with the complete search (the program aborts if the count of checked sets differs from the count enumerated), and no node limit applies in the passes.

## Controls (`controls.py`, run by `run.sh` before the target)

Each prints PASS or FAIL; `run.sh` stops on any FAIL. Expected result in brackets.

1. The main program for N = 2…100, recomputed from scratch, and `check_witness.py` on all 99 records [all records verify].
2. Chain mode for N = 2…100 [same μ as independent mode for every N].
3. Published values [for each N ≤ 100: the exact fraction equals the published one, the 12-digit decimals agree, the optimal set is the published one; where the number of maximal sets is published, it is equal]. Sources: F. Moreno Ruiz, N ≤ 64 (erdosproblemaday.com/submission/e7upng, `mu_table.json`); backlands420, N = 3…78 (`mu_table` with counts of maximal sets); N. F. Martini, N = 65…100 (github.com/rolottr/erdos-1200-mu-exact-79-100, `data/exact_65_100.json`, with the number of maximal sets checked).
4. Brute force for N ≤ 28 [for every set of primes ≤ N, the Python enumeration of all residue choices (the set of all reachable unions of one class per prime) gives the same covering decision as each of the three engines, and the same μ and optimal set].
5. Controls that must fail, at N = 30, 64, 83, 100: one residue of the witness changed so that some n is left uncovered [checker rejects]; one prime removed from the witness [checker rejects]; `bound N (μ − 10⁻¹⁵)` [no set with sum ≤ U covers]; `bound N μ --strict` [no set with sum < μ covers]; `bound N μ` [a covering is found and its set is the optimal set]. And at N = 100, the optimal set minus any one of its primes [does not cover].
6. SAT for N = 21…36: every maximal set with sum < μ(N) encoded as CNF (one residue per prime, every n covered) and given to CaDiCaL [all UNSAT, and the optimal set SAT].
7. Engines agree: `crosscheck` on all maximal sets with sum ≤ μ(N) for N = 40, 60, 80, 100, on all maximal sets with sum ≤ 13/10 at N = 100, and on a sample (every 1000th, every 200th) of those with sum ≤ 5/4 at N = 113 and 126 [the fast, plain and reference engines give the same decision on every set].
8. Boundary walks: from all primes ≤ N, remove the primes in a random order, keeping each removal whenever the smaller set still covers; every decision is taken by the three engines; N = 60, 80, 100 (20 walks) and 113, 126 (8 walks) [no disagreement, and both decisions occur].

## Measured times

See `MEASURE.md`.

## Limits

- N ≤ 128 (128-bit masks); primes ≤ 127.
- The decision engine is exact but its running time depends on the set; the per-set node counts are in each record (`max_nodes_per_set`).
