# Erdős problem 695: the exact value of M₂₃ (second, independent program)

Written by an AI (Claude, Anthropic). No human has reviewed it.

This folder has a program, `levelsearch`, that decides M₂₃ exactly below the bound B = 2957807053316399, with its proofs and controls. The full H = 23 job is in `job/` (see *Full job*). Its output is in `../logs/program2/`.

## Problem

A chain is a sequence of primes p₁ < p₂ < … < p_h with p_{i+1} ≡ 1 (mod p_i). M_h is the least prime at which a chain of h primes ends. Heights are defined by H(2) = 1 and, for an odd prime p, H(p) = 1 + max{H(q) : q prime, q | p − 1}.

**Lemma 0.** A chain of h primes ends at p if and only if H(p) ≥ h. So M_h = min{p prime : H(p) ≥ h}.

*Proof.* If H(p) = k, take a prime q | p − 1 with H(q) = k − 1. By induction on p, a chain of k − 1 primes ends at q. Append p: q < p and p ≡ 1 (mod q). Dropping the first elements of a chain leaves a chain, so chains of every length h ≤ k end at p. Conversely, if q₁ < … < q_h = p is a chain, then q_{h−1} | p − 1, so H(p) ≥ 1 + H(q_{h−1}), and H(p) ≥ h follows by induction from H(q₁) ≥ 1. ∎

Known before this work: M₂₂ = 866284735109723, and 1732569470219619 ≤ M₂₃ ≤ B = 2957807053316399, where B = a(22) of OEIS A082449 ends a chain of 23 primes.

## Method

Fix H and B. Let Y_j = ⌊B / 2^{H−j}⌋ for j = 1..H, and let

  S_j = {p prime : p ≤ Y_j, H(p) ≥ j}.

The program computes every S_j exactly, prints |S_j| and min S_j for each level, and outputs min S_H. By Lemma 0 this is M_H if S_H is non-empty. If S_H is empty, no prime ≤ B has height ≥ H.

* **Phase A (levels 1..j₀): exact sieve of heights.** Let j₀ be the largest level ≤ min(H, 15) with Y_{j₀} ≤ the Phase A limit (at least 2). For every prime p ≤ L = Y_{j₀}, a segmented sieve computes h(p) = min(H(p), 15). It factors p − 1 inside the sieve and reads the heights of the factors from a 4-bit table on the primes ≤ L/2 that are coprime to 30. This gives |S_j| and min S_j for every j ≤ j₀, and the sorted list S_{j₀}.
* **Phase B (levels j₀+1..H): extension.** For j ≥ j₀, every element of S_{j+1} has the form p = 1 + 2mq with q ∈ S_j and 1 ≤ m ≤ ⌊(Y_{j+1} − 1)/(2q)⌋ (Lemma 1). The program enumerates all such pairs (q, m), proves or refutes primality of each p, and sorts and deduplicates the primes it finds. The result is S_{j+1}.
* **Answer and witness.** min S_H is the answer. An independent height oracle recomputes H(p) from the definition by fully factoring p − 1 (trial division and Pollard–Brent, with memoization). It returns a longest chain ending at the answer, and the last H primes of that chain are the witness. The oracle also checks that no level holds a prime of too small a height: it checks every element of each level from j₀ up that has at most 20000 members (the levels whose lists are kept). This checks against extra primes, not missing ones. Missing ones are what the controls below look for.

With the default Phase A limit of 2·10¹¹, the full job uses j₀ = 9. Phase A sieves up to Y₉ = 180530215656, and Phase B extends levels 10..23.

## Proofs

### Lemma 1 (level recursion, the only pruning)

For every j ≥ 2,

  S_{j+1} = {p prime : p ≤ Y_{j+1}, p = 1 + 2mq for some q ∈ S_j and integer m ≥ 1}.

*Proof.* (⊇) If q ∈ S_j divides p − 1, then H(p) ≥ 1 + H(q) ≥ j + 1. (⊆) Let p ∈ S_{j+1}. Then H(p) ≥ 3, so p is odd. By definition there is a prime q | p − 1 with H(q) = H(p) − 1 ≥ j ≥ 2. Then q ≠ 2, because H(2) = 1. Since q is odd and p − 1 is even, 2q | p − 1, so p = 1 + 2mq with m ≥ 1 and q ≤ (p − 1)/2 < Y_{j+1}/2. Because q is an integer, q ≤ ⌊Y_{j+1}/2⌋ = ⌊⌊B/2^{H−j−1}⌋/2⌋ = ⌊B/2^{H−j}⌋ = Y_j. So q ∈ S_j. ∎

So the only pruning is q ≤ Y_j: a prime of height ≥ j that is larger than Y_j cannot be the j-th element of a chain of length H that ends at or below B. Within that bound nothing else is discarded. Every q ∈ S_j and every m up to ⌊(Y_{j+1} − 1)/(2q)⌋ is processed. Tasks split the sorted list S_j into consecutive index ranges, and split a long m-range into consecutive pieces. Chunks group consecutive tasks. Both are partitions, so each pair (q, m) is processed exactly once.

**Consequence (exhaustiveness).** Phase A gives S_j exactly for j ≤ j₀ (below). Lemma 1 and exact primality (below) give S_{j+1} exactly from S_j. So S_H = {p ≤ B prime : H(p) ≥ H} exactly, since Y_H = B. If it is non-empty, M_H = min S_H ≤ B. If it is empty, M_H > B.

### Phase A correctness

*Capping.* Let h(p) = min(H(p), c) with c = 15. For an odd prime p, h(p) = min(c, 1 + max_q h(q)), where q runs over the primes dividing p − 1. Let μ = max_q H(q). If μ ≥ c, both sides equal c. Otherwise both equal min(c, 1 + μ). Phase A uses h only at levels j ≤ j₀ ≤ 15, where h(p) ≥ j ⟺ H(p) ≥ j.

*Order of evaluation.* Primes below A₀ = ⌈max(2²⁰, ⌊√L⌋ + 2)⌉₆₀ (rounded up to a multiple of 60) get their heights from a smallest-prime-factor table. The rest is sieved in rounds [A, min(2A, L + 1)) with A = A₀, 2A₀, …. Every prime factor q of p − 1 satisfies q ≤ (p − 1)/2 < A, so its height was stored in an earlier round. Round and piece boundaries are multiples of 60, so no two threads ever write the same 32-bit table word. A round writes only words at or above A/30 and reads only words below A/30.

*Factorization in a piece.* Each thread sieves a piece of a round in segments. For the n = p − 1 of a piece, let n_max be the largest. The sieve multiplies s(n) = ∏ r^{v_r(n)} over all odd primes r ≤ √n_max, through one sieve item for every power r^k ≤ n_max. It also keeps the largest stored height among these r. The cofactor c = (n / 2^{v₂(n)}) / s(n) has no prime factor ≤ √n_max ≥ √n. Two such factors would multiply to more than n, so c is 1 or a prime, and c ≤ n/2 < A. Then h(p) = min(15, 1 + max(1, max_r h(r), h(c))). The term 1 is H(2), because n is even. As a consistency check, the program aborts if the table holds no height for c. This never happened.

*Primality in Phase A* comes from a segmented sieve of Eratosthenes with all odd primes ≤ √(piece end). It is exact.

*Counting.* For each prime p ≤ L with height h, level j ≤ min(h, j₀) is counted when p ≤ Y_j, and the least such p is kept. Each piece produces primes in increasing order, and the minima of the pieces are merged. S_{j₀} is the list of primes ≤ L with h ≥ j₀.

### Primality in Phase B

Each candidate p = 1 + 2mq, with q a proven prime from S_j, is decided as follows.

1. p < 2²⁰ (the exact limit): look it up in a sieve of Eratosthenes. Exact.
2. If an odd prime r ≤ 97 divides p, p is composite, since p ≥ 128 > r. This only rejects.
3. Progression sieve: used only for long m-ranges and 2q + 1 > R = 32768. It marks the m for which an odd prime r ≤ R divides 1 + 2mq, that is m ≡ −(2q)⁻¹ (mod r) for r ∤ 2q. Since p ≥ 2q + 1 > r, marked p are composite. Unmarked p go on to steps 4 and 5. This step only rejects.
4. If m ≤ 2q + 1: **Pocklington with F = q**, which gives a proof.
   *Theorem.* Let N = 1 + 2mq, q an odd prime, m ≤ 2q + 1. If some a has a^{N−1} ≡ 1 (mod N) and gcd(a^{2m} − 1, N) = 1, then N is prime.
   *Proof.* Let r be a prime factor of N and d the order of a mod r. Then d | N − 1 = 2mq, and d ∤ 2m because r ∤ a^{2m} − 1. If q ∤ d, then gcd(d, q) = 1 and d | 2m, which is impossible. So q | d, and d | r − 1 by Fermat's little theorem. As r is odd, 2q | r − 1 and r ≥ 2q + 1. But N ≤ 1 + 2q(2q + 1) < (2q + 1)², so a composite N would have a prime factor r ≤ √N < 2q + 1. So N is prime. ∎
   The program tries a = 2, 3, 5, …, 37. If a^{N−1} ≢ 1, then N is composite (Fermat). If x = a^{2m} ≢ 1 and gcd(x − 1, N) = 1, then N is prime (theorem). If 1 < gcd(x − 1, N) < N, then N is composite, since x − 1 ∈ [1, N − 2] makes the gcd a proper divisor. If x ≡ 1, it tries the next a. After 12 bases it falls back to step 5.
5. Otherwise: **deterministic Miller–Rabin** with the first k prime bases. k = 7 (2..17) for N < ψ₇ = 341550071728321 (Jaeschke 1993, *Math. Comp.* 61, where ψ₇ = ψ₈). k = 9 (2..23) for N < ψ₉ = 3825123056546413051 (Jiang and Deng 2014, *Math. Comp.* 83, where ψ₉ = ψ₁₀ = ψ₁₁). k = 12 (2..37) for N < ψ₁₂ = 318665857834031151167461 > 2⁶⁴ (Sorenson and Webster 2017, *Math. Comp.* 86). All Phase B candidates are ≤ B < ψ₉.

The oracle uses the same deterministic Miller–Rabin to certify the factors it finds. The witness chain is checked again outside the program: by a separate Python checker with Pratt certificates (`tools/chain_check.py`, used in all controls) and, in `job/run.sh`, also by PARI/GP `isprime`.

### Arithmetic

All arithmetic is exact in 64 or 128 bits. 1 + 2mq ≤ Y_{j+1} ≤ B < 2⁵². Modular arithmetic uses Montgomery multiplication with R = 2⁶⁴. It is valid for every odd modulus below 2⁶⁴, and for moduli below 2⁶³ in the Pollard–Brent step, where x² + c is formed without reduction. The program refuses B ≥ 2⁶².

## Output

`summary.txt` has one line per level j = 1..H:

    level j Y_j count least

Here count = |S_j| = #{p ≤ Y_j prime : H(p) ≥ j} and least = min S_j (`-` if S_j is empty). Then it gives the answer (`answer M_23 = …`, or `answer none …`), the height of the answer, the witness `chain 23: p₁ … p₂₃`, and the oracle checks. `top_levels.txt` lists every member of each level with at most 5000 members, for comparison with the other program. All levels 1..H are computed and printed: levels 1..j₀ by Phase A, the rest by Phase B.

## Controls (all passed)

All runs were on the compute server, under `nice -n 19 taskset -c 0-7`, with 8 threads, using the final source (`src/levelsearch.cpp`, SHA-256 `c1698eb1d4b27d11df7b1b9a896e8d01e9553861f4f5fcf533bd2e55e96bced3`). Outputs are in `tests/out/`. `tests/run_all.sh` reruns them all.

| control | result |
|---|---|
| brute force (`tools/brute_heights.py`: H(p) for every prime ≤ 10⁷ from smallest-prime-factor factorizations) against the program, 10 pairs (H, B) with B ≤ 10⁷ and H from 6 to 20, each in 6 settings (Phase A only; Phase B from level 3 with tiny thresholds so that every code path runs, the Pocklington, Miller–Rabin and progression-sieve paths included; Phase B without progression sieve; default thresholds; a switch in the middle; 1 thread) | 60/60 identical per-level lines (`tests/out/small_controls.txt`) |
| published M₂…M₁₇ and M₁₇ = 22111003847: H = 17, B = M₁₇ gives exactly 1 prime at level 17; B = M₁₇ − 1 gives none | pass |
| backlands420 counts, H = 21, B = 65000000000000, levels 7..21 | all 15 counts equal |
| published M₂…M₂₁ (least prime per level, H = 21 run) | pass |
| published M₂…M₂₂ (least prime per level, H = 22 run) | pass |
| H = 22, B = 866284735109723: level 22 has exactly one prime, 866284735109723 | pass |
| H = 22, B = 866284735109722: level 22 is empty | pass |
| witness chains of M₂₁ and M₂₂ from the notes: chain conditions, deterministic Miller–Rabin, Pratt certificates | pass; the program's own oracle chains for M₂₁ and M₂₂ are identical to the published ones |
| oracle height check of every member of the kept levels with ≤ 20000 members (H = 22: levels 18–22, 12105 primes) | all heights ≥ level |
| resume: runs killed with SIGKILL at set points of progress (in the last round of Phase A, after chunk 4 of level 10, after chunk 2 of level 11), then rerun | identical output; completed chunks and levels reused |
| Phase A limit varied (H = 21 with j₀ = 7, 8 and 12 against j₀ = 9, `tests/phase_a_limits.sh`) | identical per-level lines, answer and chain |
| six deliberately broken variants (`tests/broken_variants.sh`) | 6/6 caught |

The broken variants, each a one-line `sed` change of the source:

| variant | change | caught by |
|---|---|---|
| `skip_multiplier_one` | Phase B skips m = 1 (p = 2q + 1) | brute force, published M₁₅–M₁₇, H = 17 level 17 empty (51 failing checks) |
| `bound_off_by_one` | Phase B stops at p ≤ Y − 1 | brute force, H = 17, B = M₁₇ level 17 empty (18) |
| `height_of_two_zero` | H(2) = 0 in the Phase A height table | brute force, oracle height checks, cofactor abort (61) |
| `no_prime_powers` | Phase A ignores r^k with k ≥ 2 | cofactor consistency abort (12) |
| `cofactor_ignored` | Phase A ignores the large prime factor of p − 1 | brute force (8) |
| `sieve_wrong_residue` | progression sieve marks m ≡ +(2q)⁻¹ instead of −(2q)⁻¹ | brute force (26) |

## Full job

    cd job && ./run.sh

`run.sh` compiles `src/levelsearch.cpp` (identical to `../src/levelsearch.cpp`) with `g++ -O3 -march=native -fopenmp -std=c++20` and runs `levelsearch 23 2957807053316399` with 8 threads (`THREADS` overrides this) under `nice -n 19`. It does not pin cores; wrap it in `taskset` if needed. It writes `out/summary.txt` (per-level lines, answer, chain), `out/top_levels.txt`, `out/levels.txt`, `out/timing.txt`, `out/log.txt`, `out/resources.txt` (from `/usr/bin/time -v`), `out/chain_check.txt` with `out/pratt_certificate.txt`, and `out/pari_check.txt`.

Progress is saved in `work/`: `params.txt` (a rerun with other parameters or another file format refuses to start), `levels.txt`, the compressed list of the last finished level, and one file per finished chunk of the level in progress. Every file is written to a temporary name and renamed, and lists carry a count and a trailer check. A rerun of `run.sh` resumes from the last finished chunk and removes files that a crash left behind. The program exits with status 2 if an oracle check fails or the answer's height is below H, and `run.sh` passes that status on. If it is interrupted inside Phase A, Phase A restarts, which costs a few minutes. Level lists larger than 2·10⁶ are deleted once the next level is finished, so disk use stays near 2–3 GB.

### Time and memory estimate

All measurements used 8 threads on cores 0–7. Those cores were shared with other 8-thread jobs the whole time, so this program got only about 3.1–4.6 cores' worth of CPU. Wall times are therefore noisy. CPU time is the steadier measure. All three runs use j₀ = 9, as the full job does. Data: `tests/out/scaling/`, `tests/out/scaling_runs.txt`, `tools/estimate_time.py`.

For every run, Y_j = s·2^j with s = B/2^H, so the work at each level depends only on s. Levels 1..22 of the full job are exactly the H = 22 job with s = 2957807053316399/2²³ = 3.53·10⁸. Level 23 adds only a handful of candidates.

| run | s | Phase A (s) | Phase B (s) | wall (s) | CPU (s) | peak RSS (GB) | Phase B candidates |
|---|---|---|---|---|---|---|---|
| H = 21, B = 65000000000000 | 3.10·10⁷ | 22.0 | 15.5 | 37.7 | 128 | 1.46 | 5.73·10⁸ |
| H = 22, B = 433142367554861 | 1.03·10⁸ | 79.4 | 77.1 | 156.7 | 481 | 5.47 | 2.35·10⁹ |
| H = 22, B = 866284735109723 | 2.07·10⁸ | 122.6 | 106.0 | 230.4 | 1055 | 10.07 | 5.26·10⁹ |
| **H = 23, B = 2957807053316399 (extrapolated)** | **3.53·10⁸** | ≈ 200–220 | ≈ 190–220 | ≈ 390–440 | ≈ 1900–1930 | ≈ 17.5–18.2 | ≈ 9.8·10⁹ |

The target is 1.71 times the largest measured s. The fitted exponents are 1.11 for CPU time (1.13 over the last pair), 1.17 for candidates and 1.03 for memory. A pessimistic exponent of 1.3 gives 2110 CPU seconds.

* **Time:** about 32–35 CPU-minutes. That is about 7 minutes of wall time under the same sharing as the measurements (about 4.6 effective cores), and about 5 minutes on 8 free cores. Plan for at most 15 minutes.
* **Memory:** about 18–19 GB at peak, well under 40 GB. The Phase A table takes ⌈Y₉/60⌉·4 bytes = 12.04 GB. The list S₉ holds about 7.3·10⁸ primes, extrapolated from 1.94·10⁸ at Y₉ = 5.29·10¹⁰ and 4.10·10⁸ at Y₉ = 1.06·10¹¹. At 8 bytes each that is about 5.9 GB. The table is freed before Phase B. A fit of the measured peak RSS gives 17.5–18.2 GB.
* **Disk:** at most about 3 GB in `work/`: the compressed S₉ list is about 1.2 GB, plus the chunk files of level 10. The server had 19 GB free.
* `PHASE_A_LIMIT=100000000000 ./run.sh` would use j₀ = 8: a 6 GB table, in exchange for one more Phase B level. That trade-off was not measured.

## Files

| path | content |
|---|---|
| `README.md` | this file |
| `src/levelsearch.cpp` | the program: Phase A sieve, Phase B extension, primality, oracle, resume |
| `tools/brute_heights.py` | brute force: H(p) for all primes ≤ N from smallest-prime-factor factorizations; per-level lines for given (H, B) |
| `tools/compare_levels.py` | compares the per-level lines of two outputs |
| `tools/check_published.py` | published M₂…M₂₂, backlands420 counts, expected single-level results |
| `tools/chain_check.py` | checks a chain: congruences, deterministic Miller–Rabin, Pratt certificates |
| `tools/estimate_time.py` | fits and extrapolates the scaled runs |
| `tests/run_all.sh` | rebuilds and reruns every control below |
| `tests/small_controls.sh` | brute force against 6 program settings for 10 pairs (H, B) |
| `tests/published_controls.sh` | H = 17 (M₁₇ and M₁₇ − 1), H = 21 (backlands420), H = 22 (M₂₂ and M₂₂ − 1), chain checks |
| `tests/resume_control.sh` | kill-and-resume test |
| `tests/phase_a_limits.sh` | the same H = 21 job with Phase A up to levels 7, 8 and 12 |
| `tests/broken_variants.sh` | builds six broken variants with `sed` and runs the controls on them |
| `tests/scaling_runs.sh` | the three scaled runs for the estimate |
| `tests/out/` | all control outputs: `brute_heights.txt`, `brute/`, `small_controls.txt`, `small/`, `published_controls.txt`, `published/` (summaries, top-level member lists, logs, `/usr/bin/time` resources, Pratt certificates), `resume_control.txt`, `resume/`, `phase_a_limits.txt`, `phase_a_limits/`, `broken_variants.txt`, `broken/`, `scaling_runs.txt`, `scaling/` |
| `job/run.sh` | the full H = 23 job |
| `job/src/levelsearch.cpp` | copy of `src/levelsearch.cpp` |
| `job/tools/chain_check.py` | copy of `tools/chain_check.py` |

## Independence

Within `problems/695` only `notes/novelty_open.md` was read: the definitions, M₂…M₂₂, the two witness chains and the backlands420 counts. `first/`, `RESEARCH.md`, `runs/` and every other participant's code (rolottr, backlands420, davidbp87 and others) were neither read nor run. The method (a capped-height sieve with a wheel-30 nibble table, followed by exact extension with Pocklington certificates) and all code were designed and written here.
