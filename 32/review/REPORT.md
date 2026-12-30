# Referee report: Erdős problem 32, claim M(16) = 1271

**Verdict: NO REFUTATION FOUND. My search was complete.**

- For k = 16, N = 1272, my own exhaustive search decided all 75,596 subtrees (1,290,405,273 nodes) and found no set of at most 16 non-negative shifts covering [2, 1272].
- The witness for N = 1271 checks out exactly.
- Every control gave its expected outcome:
  - published M(k) for all k = 1 … 15;
  - a cover found at k = 16, N = 1271;
  - planted covers found;
  - a deliberately wrong bound caught.

## 1. Part (a): the witness

A = {0, 1, 5, 7, 8, 14, 16, 17, 21, 25, 45, 60, 144, 206, 208, 279} has 16 distinct elements. Every n in [2, 1271] is p + a with p prime and a in A. I checked this twice, once with a sieve and once with trial division (`check_cover.py`). The first n it misses is 1272. A perturbed witness (279 replaced by 278) fails at n = 340, as it should. All published witnesses for k = 1 … 15 also cover [2, M(k)], and each misses M(k) + 1 (`check_published.py`).

## 2. Part (b): my search

The search is `ref32_v2.cpp`, written from scratch. It does not split by parity: it is one direct depth-first search over shifts, branching on an uncovered integer. All arithmetic is on integers and bitsets. The primes come from an Eratosthenes sieve up to N.

**Notation.** cov(a) = {a + p : p prime} ∩ [2, N]. A state is (U, L, r): U is the set of uncovered integers, L is the set of shifts still allowed, and r is the budget. Φ(U, L, r) means "some T ⊆ L with |T| ≤ r has U ⊆ ∪_{a∈T} cov(a)". The root is U = [2, N], L = {0, …, N − 2}, r = k. Shifts above N − 2 cover nothing in [2, N], so leaving them out loses no solution.

**Rule R0 (useless shifts).** If cov(a) ∩ U = ∅ (in particular when a + 2 > max U), then Φ(U, L, r) = Φ(U, L \ {a}, r).
*Proof:* removing a from any cover leaves a cover of no larger size.

**Rule R1 (branching with sibling exclusion).** Pick n ∈ U. Let C = {a ∈ L : n − a is prime} = (a_1, …, a_m), in any order. Then Φ(U, L, r) = OR over i of Φ(U \ cov(a_i), L \ {a_1, …, a_i}, r − 1), and it is false if m = 0.
*Proof:* any cover T must contain an element of C, since n has to be covered. Let i be the least index with a_i ∈ T. Then T \ {a_i} ⊆ L \ {a_1, …, a_i}, it has at most r − 1 elements, and it covers U \ cov(a_i). The converse is immediate.

I choose n to minimise |C| (the fewest live candidates), and order C by decreasing |cov(a) ∩ U|. Both choices affect speed only.

**Rule R2 (r = 1).** Φ(U, L, 1) holds iff L ∩ ⋂_{n∈U} {a : n − a prime} ≠ ∅. This is the definition, evaluated as a bitset intersection.

**Lemma P (residues of covered integers).** Let a ≡ c (mod 6). Then a + 2 lies in class c + 2, a + 3 lies in class c + 3, and a + p for a prime p ≥ 5 lies in class c ± 1, because p ≡ ±1 (mod 6). So a covers nothing in classes c and c + 4. Also, a + p has the parity of a only when p = 2.
For each live shift a of class c, I define:

- g1(a) = |{n ∈ U, n ≡ c + 1 (mod 6), n − a prime ≥ 5}|;
- g2(a), the same count for class c − 1;
- b2(a) = [a + 2 ∈ U] and b3(a) = [a + 3 ∈ U].

**Regions.** I use nine regions R_i: the six residue classes of U mod 6, the even part of U, the odd part of U, and U itself. For shift a of class c, own_i(a) = |cov(a) ∩ U ∩ R_i| is:

| region | own_i(a) |
|---|---|
| class c + 1 | g1 |
| class c − 1 | g2 |
| class c + 2 | b2 |
| class c + 3 | b3 |
| classes c and c + 4 | 0 |
| parity of c | b2 |
| opposite parity | g1 + g2 + b3 |
| all of U | g1 + g2 + b2 + b3 |

Let top_{c,i}(j) be the sum of the j largest values of own_i over the live shifts of class c (all of them if there are fewer than j). For 0/1-valued own_i this is min(j, #ones).

**Rule R3 (class-count bound).** If Φ(U, L, r) holds, some vector (n_0, …, n_5) of non-negative integers with Σ n_c = r satisfies |U ∩ R_i| ≤ Σ_c top_{c,i}(n_c) for all nine i. If no such vector exists, I prune the state.
*Proof:* by R0 we may take a cover T ⊆ L of live, useful shifts. By the union bound, |U ∩ R_i| ≤ Σ_{a∈T} own_i(a) = Σ_c Σ_{a ∈ T, a ≡ c} own_i(a). That is at most Σ_c top_{c,i}(|T ∩ class c|). Raise the class counts to total exactly r: top sums of non-negative values do not decrease in j, so the inequalities still hold.

**Rule R4 (shift exclusion).** For a live shift a, if no vector (m_c) with Σ m_c = r − 1 satisfies own_i(a) + Σ_c top_{c,i}(m_c) ≥ |U ∩ R_i| for all nine i, then no cover T ⊆ L with |T| ≤ r contains a. I then remove a from L for the whole subtree.
*Proof:* suppose such a T contains a. The union bound gives |U ∩ R_i| ≤ own_i(a) + Σ_{b ∈ T\{a}} own_i(b) ≤ own_i(a) + Σ_c top_{c,i}(m_c), where m counts T \ {a} by class, raised to total r − 1 as in R3. The top sums are taken over all live shifts, a included, so they can only be larger than what T \ {a} uses. The statement is about every cover T ⊆ L, so all failing shifts of one state can be removed at the same time.
In the code, each vector m gives deficits d_i = |U ∩ R_i| − Σ_c top_{c,i}(m_c), and a shift passes if own(a) ≥ d componentwise. A shift of class c needs d ≤ 0 on classes c and c + 4, and d ≤ 1 wherever its own value is 0/1.

**Why the search is complete.** Every step replaces Φ by an equivalent condition: R0, R1, R2 and R4 are equivalences, and R3 discards only states where Φ is false. Induction on the tree shows the root returns "no cover" only if Φ([2, N], {0, …, N − 2}, k) is false.
I expanded the tree serially to depth 8 (83,239 nodes) and solved the 75,596 open states there independently on 8 threads. Each state's result and node count went to `log_k16_N1272.txt`. All 75,596 indices 0 … 75,595 are present, each with result 0 and no cover line. The per-task node counts plus the 83,239 root nodes give the reported total exactly.

## 3. Main result

| run | result | complete | subtrees | nodes | wall time |
|---|---|---|---|---|---|
| k = 16, N = 1272 | no cover | yes | 75,596 / 75,596 | 1,290,405,273 | 4,562.5 s on 8 threads |

- **Nodes by remaining budget r:** r = 5: 441,653,071; r = 4: 774,434,284; r = 3: 32,970,188; r = 2: 19,122,990; r = 1: 30,464.
- **Exclusions:** R4 removed 246,365,095,102 shifts in total.
- **Largest subtree:** 229,108 nodes.
- **Machine:** AMD EPYC 7502P, cores 8–15, nice 19, built with g++ 13.3 -O3 -march=native.
- **Sources:** the source used for the run is identical to the one here (`ref32_v2.cpp`, md5 c787a1de…).

## 4. Controls

All the searches below are the same binary as the main run, unless stated otherwise.

**4.1 Published M(k), k = 1 … 15.** For every k from 1 to 15, the search finds a cover at N = M(k) and none at M(k) + 1. Each cover it finds was re-checked from the definition. Some of those covers differ from the published witnesses: k = 4, 6, 7, 9 and 11 with this search, and k = 12 with the first version. That is fine: covers are not unique.

| k | cover at M(k): nodes | no cover at M(k)+1: nodes | time at M(k)+1, 8 threads |
|---|---|---|---|
| 8 | 150 | 154 | < 0.01 s |
| 9 | 1,308 | 1,564 | < 0.01 s |
| 10 | 802 | 2,920 | 0.01 s |
| 11 | 1,926 | 12,653 | 0.02 s |
| 12 | 5,478 | 47,692 | 0.08 s |
| 13 | 347,110 | 996,880 | 1.6 s |
| 14 | 4,404,415 | 8,373,519 | 17.7 s |
| 15 | 33,746,905 | 131,985,581 | 296.4 s |

For k = 15, the cover found at 958 is exactly the published witness. The run at 959 independently confirms M(15) = 958, which the published repository says rested on a single solver.

**4.2 The same search without R2 and R4** (`ref32_search.cpp`, the first version). Its verdicts agree for k = 1 … 14, but it needs many more nodes: k = 12 at 535 takes 730,870; k = 13 at 592 takes 21,376,526; k = 14 at 803 takes 162,653,494 (432 s). Exclusion (R4) therefore changes the node counts by roughly 15 to 21 times, and no verdict.

**4.3 A search with no bound at all** (`brute_small.py`, Python). It branches on the smallest uncovered integer over all primes and uses only the budget. For k = 1 … 10, it finds a cover at M(k) and none at M(k) + 1. At k = 10 it takes 136,802,275 nodes at 302 (cover) and 194,566,167 nodes at 303 (none).

**4.4 k = 16, N = 1271: the search must find a cover.** It did, after 638,740,499 nodes and 1,990.5 s. The cover is {0, 1, 5, 7, 8, 14, 16, 17, 21, 25, 45, 60, 144, 206, 208, 279}, re-checked from the definition. Replaying the depth-8 split (`ref32_locate.cpp`) shows exactly 1 of the 75,642 subtrees consistent with that witness, number 38815, and that is where the cover was found. R3 and R4 therefore kept the witness alive along its whole path in the k = 16 tree. The same check for k = 15 at 958 points to subtree 1557, which is where that cover was found.

**4.5 Planted covers.** I drew a random T: 0 plus K − 1 shifts, two thirds of them from [0, 63] and one third from [0, N − 2]. Then U = ∪ cov(T) ∩ [2, N], and the search must find some cover of U with at most K shifts (`ref32_v3.cpp`, mode `planted`). Every instance that finished found a verified cover, and none was missed:

| N | K | found |
|---|---|---|
| 200 | 6 | 200 / 200 |
| 400 | 8 | 200 / 200 |
| 600 | 10 | 200 / 200 |
| 900 | 12 | 20 / 20 |
| 1000 | 13 | 10 / 10 |
| 1100 | 14 | 10 / 10 |
| 1272 | 16 | 8 / 8 distinct seeds (seeds 1–5 ran twice) |
| 1272 | 15 | 1 / 1 |

Some instances hit their time cap without finishing; I count those as neither found nor missed:

- the first attempts with 200 seeds at (N, K) = (900, 12), (1272, 14) and (1272, 16) hit a 300 s cap, and that version printed only at the end;
- in the last round, seeds 9–40 at (1272, 16), seeds 2–20 at (1272, 15) and all seeds at (1200, 15) hit a 600 s cap.

**4.6 Must-fail controls.**
- **Wrong bound.** I made every inequality in R3 and R4 demand one unit more than is valid (parameter `wrongBound = 1`, with R2 off). It then wrongly reports no cover at M(k) for k = 10, 11, 12 and 13, and it misses 200 / 200 planted covers at (400, 8) and at (600, 10). So the controls do catch an over-aggressive pruning rule.
- **Perturbed witness.** 279 replaced by 278 is rejected at n = 340.

## 5. Things I looked at as possible problems

- **Nothing that contradicts the claim.** The published witness covers exactly to 1271, the k = 16 search at 1272 is complete and empty, and every lower k matches the published table.
- **R4 is the critical rule:** the main run removed about 2.5 × 10^11 shifts through it. Its proof is in section 2, and it is tested in three ways:
  - the version without R4 agrees on every verdict up to k = 14;
  - the k = 16, N = 1271 control re-finds the witness in the one subtree that must contain it;
  - the planted and must-fail tests behave as expected.
- **How independent my bound is.** Before writing my code I read the prose of the published repository (README and SUBMISSION_DRAFT.md), as allowed. Its mod-6 and parity counting lemmas have the same idea as my R3 and R4. My formulation (nine regions, an exact enumeration of class vectors, deficit vectors for exclusion), the proofs and the code are my own. I did not read or run anyone else's code. The bound-free search (4.3) and the search without R4 (4.2) do not depend on that idea.
- **It is not a parity split.** My search never treats the even and odd shifts separately; parity enters only as two of the nine counting regions. Its node counts are therefore not comparable with a parity-split search.
- **Uniqueness was not checked.** At N = 1271 the control stopped at the first cover. Of the 38,810 subtrees completed by then, the other 38,809 held no cover, but whether the witness is unique is not established.
- **The prize.** On erdosproblemaday.com, problem 32 appears with a $50 prize.

## Files

All under `problems/32/review/referee/`:

- `check_cover.py` and `check_published.py` check witnesses from the definition (sieve and trial division).
- `ref32_v2.cpp` is the main search (R0–R4); it was used for k = 1 … 16.
- `ref32_v3.cpp` is the same search plus the planted-cover mode, and `ref32_locate.cpp` is the same search plus the witness-locating mode.
- `ref32_search.cpp` is the first version, without R2 and R4, used as a cross-check up to k = 14. `ref32_profile.cpp` is the same with node counts by r.
- `brute_small.py` and `brute_one.py` are the search with no bound.
- The main runs left these logs:
  - `out_k16_N1272.txt`, `err_k16_N1272.txt` and `log_k16_N1272.txt` (one line per subtree);
  - `out_k16_N1271.txt`, `err_k16_N1271.txt` and `log_k16_N1271.txt`;
  - `log_k15_N958.txt` and `log_k15_N959.txt`.
- The planted tests left `planted_*.txt` and `plantedB_*.txt`, and the bound-free search left `brute_k9.txt` and `brute_k10.txt`.

