# Erdős #388, case (52, 4): program 1

Question. Does P₅₂(x) + 1 = w² have an integer solution with x ≥ 1, where
P_k(x) = x(x+1)⋯(x+k−1)? If it has none, x(x+1)⋯(x+51) = y(y+1)(y+2)(y+3) has no
solution either, because y(y+1)(y+2)(y+3) = (y² + 3y + 1)² − 1.

Program 1 gives an exhaustive search with checkable output. It has two parts. A sieve
covers 1 ≤ x ≤ x₁. Above x₁, Runge's method reduces the question to a finite loop over
an integer ℓ. A double-double prefilter with a proved error bound only discards ℓ whose
window is certainly missed. Every remaining ℓ is decided in exact GMP arithmetic.
Program 2, in `../second/`, is being written independently with a different design.
Nothing here uses it.

## Files

| path | content |
|---|---|
| `src/runge.py` | exact Runge data (Python `fractions`): Q, D, c, c′, c″; the enclosure proof; the window; the ℓ range; the double-double split of L; the exact evaluation of the prefilter error constants. Writes the parameter file and the proof log. |
| `src/search.cpp` | the search (C++17, GMP, AVX2/FMA): sieve, ℓ-loop, chunked checkpointing, threads, and `selfcheck`. |
| `src/summary.py` | reads the chunk files, checks that they cover both ranges exactly, re-verifies every window hit and every sieve survivor with Python integers, and writes `summary.txt` with the final `RESULT` line. |
| `tests/` | controls (`controls.sh`, `broken.sh`, `rates.sh`, `resume.sh`, helpers `common.sh`, `cases.sh`, `planted_values.py`). |
| `tests/out/` | outputs of the controls: `controls.txt`, `broken.txt`, `rates.txt`, `rates_repeat.txt`, `resume.txt`, the k = 52 proof log `proof_k52.txt`, and every control run's `summary.txt` and proof log in `runs/`. |
| `job/` | ready-to-run job for the full k = 52 search: `run.sh` plus byte-identical copies of the three sources. |

## 1. Reduction

Let k = 2m, m = 26, and X = 2x + k − 1, so X is odd and X ≥ k + 1 for x ≥ 1. Then
2^k P_k(x) = ∏_{i=1}^{m} (X² − (2i−1)²), and

    F(X) = ∏_{i=1}^{m} (X² − (2i−1)²) + 4^m = 2^k (P_k(x) + 1).

P_k(x) + 1 = w² if and only if F(X) = Y², with Y = 2^m |w| ≥ 0. F is monic, even and of
degree 2m. Write u = X² and F(X) = G(u).

## 2. Runge data (exact)

`runge.py` expands √F at X = ∞ as a power series in z = 1/X² with exact rationals. Put
g(z) = z^m G(1/z) = ∏(1 − (2i−1)² z) + 4^m z^m. The coefficients of √g = Σ aₙ zⁿ follow
from a₀ = 1 and aₙ = (gₙ − Σ_{j=1}^{n−1} a_j a_{n−j})/2. Then

    √F(X) = Q(X) + c/X² + c′/X⁴ + c″/X⁶ + …,
    Q(X) = q(u) = Σ_{n=0}^{m/2} aₙ u^{m/2−n},  c = a_{m/2+1},  c′ = a_{m/2+2},  c″ = a_{m/2+3}.

For k = 52 (full listing in `tests/out/proof_k52.txt`):

- D, the lcm of the denominators of q, is **1**. So Q has integer coefficients and Q is monic.
- c = −893551562749223343345132652559085889781760 ≈ −8.935516·10⁴¹ ≈ −2^139.36. This
  matches the ≈ 8.94·10⁴¹ of the specification.
- c′ = −2265848319326452260389185487073887048597372928 ≈ −2.265848·10⁴⁵.
- c″ ≈ −5.743850·10⁴⁸. Both c and c′ are negative.
- S = F − Q² has degree 24 = m − 2 in X, and its leading coefficient is 2c. Both facts
  are checked exactly as a consistency test of the series.

## 3. Enclosure lemma (proved for the chosen X₁, exact arithmetic)

Put R_hi = Q + c/X² and R_lo = Q + c/X² + 2c′/X⁴. **Lemma.** For every real X ≥ X₁:
R_lo(X) > 0 and R_lo(X) < √F(X) < R_hi(X).

Proof. The following polynomials in u = X² are formed exactly:

- H(u) = (u q(u) + c)² − u² G(u) = X⁴ (R_hi² − F). It has degree 13 in u, and its
  leading coefficient is −2c′ > 0.
- Lo(u) = u⁴ G(u) − (u² q(u) + c u + 2c′)² = X⁸ (F − R_lo²). It has degree 15, with
  leading coefficient −2c′ > 0.
- Rlo(u) = u² q(u) + c u + 2c′ = X⁴ R_lo. It has degree 15, with leading coefficient 1.

For p(u) = Σ bᵢ uⁱ with b_n > 0, assume b_n Tⁿ > Σ_{i<n} |bᵢ| Tⁱ for some T > 0. Then for
every u ≥ T:

    p(u)/uⁿ ≥ b_n − Σ_{i<n} |bᵢ| u^{i−n} ≥ b_n − Σ_{i<n} |bᵢ| T^{i−n} > 0.

So p has no real root u ≥ T (a Cauchy-type root bound), and p > 0 on [T, ∞). The
inequality is checked in exact integers at T = U₁ = X₁². For the record, it already holds
at T = 2^14 (H, Rlo) and T = 2^15 (Lo), so all real roots satisfy X < 2^7.5 ≪ X₁; the
Fujiwara bounds are similar. Hence R_lo > 0, F < R_hi² and F > R_lo² for X ≥ X₁. Since
R_hi > R_lo > 0, taking square roots gives the lemma. ∎

As an independent sanity check, the proof log also tests R_lo² < F < R_hi² exactly at
X = X₁, X₁ + 1, 10²⁰ + 1 and 3·10²¹ + 7.

## 4. Integrality, the window, and one X per ℓ

Let F(X) = Y² with integers X ≥ X₁ and Y ≥ 0. By the lemma R_lo < Y < R_hi. Since
D·Q has integer coefficients, ℓ = D(Q(X) − Y) is an integer. Here D = 1.
Q − R_hi < Q − Y < Q − R_lo gives

    D|c| < ℓ X² < D|c| + 2D|c′|/X² ≤ D|c| + D ε,   ε = 2|c′|/X₁².

In particular ℓ ≥ 1. ℓX² is an integer, so the window is L ≤ ℓX² ≤ U with
L = ⌊D|c|⌋ + 1 and U = ⌈D|c| + Dε⌉ − 1, both computed exactly. For k = 52 and
x₁ = 3·10¹⁴: W = U − L = 12588046218478149 ≈ 1.2588·10¹⁶.

**ℓ range.** X ≥ X₁ gives ℓX₁² ≤ ℓX² ≤ U, so 1 ≤ ℓ ≤ ℓ_max = ⌊U/X₁²⌋ = 2482087674302.
The program tests every ℓ in [1, ℓ_max].

**One X per ℓ.** Let X_ℓ = ⌈√(L/ℓ)⌉ = ⌈√⌈L/ℓ⌉⌉, the least X with ℓX² ≥ L. Then
ℓ(2X_ℓ + 1) > 2√(ℓ · ℓX_ℓ²) ≥ 2√L, and 4L > W² is checked exactly. So
ℓ(X_ℓ + 1)² > L + W = U, and X_ℓ is the only X in the window. For each ℓ the program
decides exactly whether ℓX_ℓ² ≤ U ("window hit"). For every hit it tests exactly whether
F(X_ℓ) is a perfect square and whether X_ℓ is odd. It records every hit.

**Split and boundary convention.** X₁ = 2x₁ + k − 1. The sieve covers 1 ≤ x ≤ x₁. The
ℓ-loop covers every integer X ≥ X₁, of either parity. For x > x₁, X = 2x + 51 ≥ X₁ + 2.
The single point x = x₁ (X = X₁) is covered by both.

## 5. Sieve for 1 ≤ x ≤ x₁

If P_k(x) + 1 = w², then for every prime p, (P_k(x) + 1) mod p is 0 or a quadratic
residue (Euler's criterion). Let ok_p(r) record this property for r = x mod p.
Primes p ≤ k are useless, because p | P_k(x) for every x. Primes just above k are nearly
useless: p = 53 keeps every residue (Wilson), and p = 59 rejects only residues among the
7 where the 52-term window avoids 0. So the sieve does not take "the smallest primes
above k". It computes the rejected fraction of every prime k < p ≤ 8192 and takes the
best ones.

- **Dense phase (bit-parallel).** The 14 primes p ≤ 2048 with the largest rejected
  fraction, for k = 52: 1373, 1327, 1097, 1693, 1471, 1999, 1439, 971, 1511, 839, 2017,
  1879, 541, 1907. Each rejects 51–53 % of residues.
- **Sparse phase.** The next 52 best primes, up to 7829.

Bit b of the 64-bit word T_p[r] is ok_p((r + b) mod p). Since gcd(64, p) = 1, the word
sequence S_p[i] = T_p[64i mod p] is periodic with period p. It is stored extended to
length p + B (B = 2048 words = 131072 numbers per block). For a block starting at x₀,
word i needs T_p[(x₀ + 64i) mod p] = S_p[j + i] with j = (x₀ mod p)·64⁻¹ mod p. So the
dense phase is a contiguous AVX2 AND of 14 unaligned streams. Between blocks,
j ← (j + B) mod p. Words that are still nonzero after the dense phase (about 0.2 %) are
AND-ed with the sparse primes until they become zero. Bits beyond the chunk end are
masked. Every surviving x gets the exact test: P_k(x) + 1 is computed in GMP and
checked with `mpz_perfect_square_p`, and `summary.py` checks it again with `math.isqrt`.

**Sieve correctness.** A true solution passes every ok_p, so it survives and is then
found by the exact test. Any choice of primes is therefore valid, and the choice affects
only speed. The word layout is tested in two ways by `search selfcheck` (see Controls).
First, on random ranges, against a direct test that computes ∏(x+i) mod p for each x
and each prime. Second, across block boundaries, against per-x lookups in the residue
tables. The k = 4 and k = 6 controls test the whole pipeline.

## 6. ℓ-loop for X ≥ X₁

**Exact part.** For ℓ < ℓ_dd = ⌈L/2^120⌉ = 672234, i.e. where X_ℓ > 2^60 (up to ≈ 2^70
at ℓ = 1), every ℓ is decided in GMP: q = ⌈L/ℓ⌉, X = ⌈√q⌉ (via `mpz_sqrtrem`), then the
test ℓX² ≤ U. The code also asserts ℓX² ≥ L > ℓ(X−1)².

**Prefilter part (ℓ ≥ ℓ_dd, so a = √(L/ℓ) ≤ 2^60).** The IEEE binary64 operations, in
round-to-nearest, are as follows. Here u = 2^−53, RN means one rounding, "fma" means one
rounding of the exact a·b + c, and the constants are C₃ = RN(1/(2L_h)) and the
double-double split L_h = RN(L), L_l = RN(L − L_h):

| step | operation |
|---|---|
| 1 | inv = RN(1/ℓ) |
| 2 | q_h = RN(L_h · inv) |
| 3 | r = fma(−q_h, ℓ, L_h) |
| 4 | t₁ = RN(r + L_l) |
| 5 | q_l = RN(t₁ · inv) |
| 6 | s_h = RN(√q_h) |
| 7 | e = fma(−s_h, s_h, q_h) |
| 8 | t₂ = RN(e + q_l) |
| 9 | w = RN(ℓ · C₃); y = RN(s_h · w) (y ≈ 1/(2s_h)) |
| 10 | s_l = RN(t₂ · y) |
| 11 | n = ⌊s_h⌋; g = RN((s_h − n) + s_l); d = \|g − nearest(g)\| |

ℓ passes if d ≤ θ. Every ℓ that passes gets the exact test above. Step 11 is exact
except for the rounding of g. s_h ≥ 1 and n ≤ s_h < n + 1 ≤ 2n, so s_h − n is exact by
Sterbenz. g − nearest(g) is exact by Sterbenz when |g| ≥ 1/2 and trivially exact
otherwise. So d = dist(g, ℤ) exactly.

### Prefilter error bound (proof)

Standard model: each operation returns (exact)(1 + δ) with |δ| ≤ u. All quantities here
are far from underflow and overflow. An absolute term of 2^−1074 per operation would add
less than 2^−1000 in total, which the final 4u absorbs. The parameter file supplies L_h
and L_l. `search` checks them exactly (mpq) before running: |L − L_h| ≤ uL,
|L_l| ≤ u(1+u)L, and |L − L_h − L_l| ≤ ε_L L with ε_L = u². Let q = L/ℓ and a = √q.

1. inv = (1/ℓ)(1+δ₀) and q_h = (L_h/ℓ)(1+α) with |α| ≤ A₁ = 2u + u².
   r_ex := L_h − q_h ℓ = −αL_h, so |r − r_ex| ≤ u A₁ (1+u) L.
2. |r + L_l| ≤ B₁ L with B₁ = A₁(1+u)² + u(1+u). Also |t₁ − (r + L_l)| ≤ u B₁ L,
   |q_l − t₁/ℓ| ≤ A₁(1+u) B₁ q, and |q_l| ≤ B₂ q with B₂ = (1+A₁)(1+u)B₁.
3. q̂ := q_h + q_l. From L/ℓ = q_h + (r_ex + L_l + e_L)/ℓ:
   q̂ − q = (q_l − t₁/ℓ) + (t₁ − (r+L_l))/ℓ + (r − r_ex)/ℓ − e_L/ℓ, so |q̂ − q| ≤ G₁ q with
   G₁ = A₁(1+u)B₁ + uB₁ + uA₁(1+u) + ε_L ≈ 12u². Also |q_h − q| ≤ G₂ q with G₂ = G₁ + B₂.
4. e₀ := q_h − s_h² = −q_h(2δ₅ + δ₅²), so |e₀| ≤ B₃ q with B₃ = (2u+u²)(1+G₂). Then
   |e − e₀| ≤ uB₃q, |e + q_l| ≤ B₄ q with B₄ = (1+u)B₃ + B₂, and |t₂ − (e + q_l)| ≤ uB₄q.
5. y·2s_h = s_h² ℓ/L_h ·(1+δ₈)(1+δ₉)(1+δ₁₀) = (1+α)(1+δ₅)²(1+δ₈)(1+δ₉)(1+δ₁₀). So
   y = (1+κ)/(2s_h) with |κ| ≤ K₁ = (1+u)⁷ − 1.
6. s_h ≥ √q (1−G₂)(1−u) =: √q·S_lo. Take the Newton value N = (e₀ + q_l)/(2s_h) = (q̂ − s_h²)/(2s_h). Then
   |s_l − N| ≤ [uB₄ + uB₃ + (1+u)B₄((1+K₁)(1+u) − 1)] √q/(2S_lo) =: E₁ a.
7. (s_h + N) − √q̂ = (s_h − √q̂)²/(2s_h), and |s_h − √q̂| ≤ E₂ √q with
   E₂ = u(1 + G₂/2) + B₂/(2 − G₁ − G₂). So this term is ≤ E₃ a with E₃ = E₂²/(2S_lo).
8. |√q̂ − √q| ≤ G₁ q/(√q (2 − G₁)) =: E₄ a.
9. Hence |s_h + s_l − a| ≤ E_total·a with E_total = E₁ + E₃ + E₄. Also |s_l| ≤ E₅ a with
   E₅ = (1+u)B₄(1+K₁)(1+u)/(2S_lo), and the rounding of g adds at most u(1 + |s_l|).

`runge.py` evaluates this chain exactly with u = 2^−53 (see the proof log). The results
are E_total = 32.625… u², so K_η = 33, and E₅ = 2.5… u, so K_sl = 3. The program
refuses to run with smaller constants. The total error of d is
|d − dist(a, ℤ)| ≤ (K_η + K_sl) u² a + u.

**Pass criterion.** Let [a, b] = [√(L/ℓ), √(U/ℓ)]. A window hit means some integer X
satisfies a ≤ X ≤ b, so dist(a, ℤ) ≤ b − a = W/(√ℓ(√L + √U)) ≤ W/(2√(ℓL)). For a block
of 4096 consecutive ℓ starting at ℓ_s, both a and b − a decrease in ℓ. The program uses

    θ = 1.25 · ( W/(2√(ℓ_s L_h)) + (K_η + K_sl) u² √(L_h/ℓ_s) ) + 4u,

evaluated in double. The factor 1.25 covers the few-u relative rounding in evaluating θ
and the difference between L_h and L. The term 4u covers the additive u and the
underflow slack. So every ℓ with a window hit has d ≤ dist(a, ℤ) + (K_η+K_sl)u²a + u ≤ θ
and goes to the exact test. The program also checks θ < 1/4. For k = 52, θ ranges from
≈ 1.0·10⁻⁸ (at ℓ_dd) to ≈ 5.3·10⁻¹² (at ℓ_max). The pass rate is about 2θ per ℓ.

The proof assumes that the compiled code performs exactly these operations. The sources
are compiled with `-ffp-contract=off`, so the compiler fuses no multiply-add of its own.
The vector kernel (AVX2 intrinsics) and a scalar kernel (`std::fma`, `std::sqrt`) are
compared bitwise by `selfcheck`. `selfcheck` also compares d with the exact distance,
computed as ⌊√(L·2^256/ℓ)⌋ in GMP, on 400000 random ℓ. The largest error observed for
k = 52 is 14.1 u²a, below the proved (K_η + K_sl) u² a + u = 36 u² a + u.

## 7. Checkpointing, threads, output

`search search <params> <outdir> all` splits [1, x₁] and [1, ℓ_max] into chunks. In the
job, a sieve chunk is 2^38 numbers (≈ 7.6 s on a quiet machine) and an ℓ chunk is 2^32 values (≈ 7.2 s):
1092 + 578 chunks. A pool of `THREADS` threads (default 20) takes chunks. Each chunk
result is written to a temporary file, `fsync`ed, and renamed to
`chunks/<s|l>_NNNNNNN.txt`. On restart, complete chunk files are skipped. The resume
refuses if `config.txt` (parameters, sieve primes, build variant) or a chunk header
differs. `summary.py` checks that the chunks tile both ranges with no gap or overlap,
that the tested counts add up, and re-verifies every hit and survivor. It prints
`RESULT k=52 solutions=<n>` only for a complete full-range run; otherwise it prints
`INCOMPLETE`.

## 8. Rates, choice of x₁, estimate

All rates were measured on the compute server (AMD EPYC 7502P, Zen 2) under
`nice -n 19`, pinned to cores 0–3. Other jobs were running on the machine, unpinned, so
the rates depend on the load:

| measurement | load average | sieve, x ≈ 2·10¹⁴ (per thread) | ℓ prefilter, ℓ ≈ 10¹² (per thread) |
|---|---|---|---|
| development runs of `rates.sh` | ≈ 16 | 3.63–3.76·10¹⁰ x/s (0.027 ns/x) | 6.00·10⁸ ℓ/s (1.666 ns/ℓ) |
| `tests/out/rates.txt` | ≈ 22 | 2.62·10¹⁰ x/s (0.038 ns/x) | 6.02·10⁸ ℓ/s (1.661 ns/ℓ) |
| `tests/out/rates_repeat.txt`, 4 threads | ≈ 24 | 1.8–2.5·10¹⁰ x/s | 4.9–6.0·10⁸ ℓ/s |

The sieve is bound by L2 bandwidth and reacts to load more than the compute-bound ℓ
loop does. At the same load, rates scale linearly from 1 to 4 threads. The exact part
(ℓ < 672234) runs at about 2.5·10⁶ ℓ/s, about 0.3 s in total.

**Choice of x₁.** The cost is C(x₁) = x₁·C_s + (|c|/X₁²)·C_ℓ. It is minimal where
(2x₁)³ = 4|c| C_ℓ/C_s. That gives x₁ ≈ 3.0·10¹⁴ with the quiet-machine rates and
x₁ ≈ 2.7·10¹⁴ with the loaded ones. The minimum is flat: at the loaded rates,
C(3·10¹⁴) exceeds C(2.7·10¹⁴) by about 1 %. **Choice: x₁ = 3·10¹⁴,
X₁ = 600000000000051**, ε ≈ 1.2588·10¹⁶, ℓ_max = 2482087674302.

**Estimate for the full k = 52 run** (3·10¹⁴ sieved x, 2.482·10¹² values of ℓ):

| load | sieve | ℓ-loop | total | on 20 threads |
|---|---|---|---|---|
| quiet machine | 8.3·10³ s | 4.1·10³ s | ≈ 12.4·10³ thread-s ≈ 3.5 CPU-h | ≈ 10–11 min |
| loaded (rates.txt) | 11.5·10³ s | 4.1·10³ s | ≈ 15.6·10³ thread-s ≈ 4.3 CPU-h | ≈ 13 min |
| heavily loaded (rates_repeat) | ≈ 14·10³ s | ≈ 4.5·10³ s | ≈ 18.5·10³ thread-s ≈ 5.1 CPU-h | ≈ 15 min |

Add about 15 s for the selfcheck and the summary. If fewer than 20 cores are actually
free, the wall time grows in proportion. The chunking keeps every interruption cheap:
at most one chunk (≈ 7–12 s) per thread is lost. The expected number of window hits is
about Σ(b − a) ≈ W/X₁ ≈ 21, of both parities. Essentially no sieve survivors are
expected: none appeared in [1, 10¹¹] or in any rate test.

## 9. Controls and results

Everything below ran on the compute server with 4 threads on cores 0–3 under
`nice -n 19`. The outputs are in `tests/out/`.

### Sieve (`controls.txt`, group `sieve`)
- k = 4, x ∈ [1, 2·10⁵]: all 200000 x survive, and P₄(x) + 1 is a square for all of
  them (it is (x² + 3x + 1)²). **PASS.**
- k = 6, x ∈ [1, 2·10⁶]: exactly one survivor, x = 2, with P₆(2) + 1 = 5041 = 71². **PASS.**

### Selfcheck (`controls.txt`, group `selfcheck`)
For k = 52, 44 and 6, the sieve block machinery matches the direct product test on
≈ 1.4·10⁵ numbers and the per-x table test on ≈ 2.6·10⁶ numbers across block boundaries.
For k = 52 and 44, the vector and scalar prefilter agree bitwise on 400000 ℓ, and the
error of d is within the proved bound.

### Full runs with the x_max of Martínez Llinares (group `small`)
| k | x₁ | ℓ range | window hits | sieve survivors | result |
|---|---|---|---|---|---|
| 32 | 10⁹ | 10343 | 0 | 0 | solutions=0 |
| 36 | 2·10¹⁰ | 128835 | 0 | 0 | solutions=0 |
| 40 | 4·10¹¹ | 1987518 | 0 | 0 | solutions=0 |

### Full runs with the published x₁ (groups `published`, `referee`)
| k | x₁ | our ℓ range | published ℓ | our window hits (X odd) | published candidates | survivors | result | wall (4 threads) |
|---|---|---|---|---|---|---|---|---|
| 44 | 5·10¹¹ | 9,523,819,742 | 9,523,819,743 (Torres) | 16 (7) | 16 | 0 | solutions=0 | 14 s |
| 48 | 1.8·10¹³ | 65,636,243,328 | 65,636,243,329 (Torres) | 8 (4) | 8 | 0 | solutions=0 | 209 s |
| 44 | 4.5·10¹¹ | 11,757,802,150 | 11,757,802,150 (referee) | 19 (8) | 19 | 0 | solutions=0 | 13 s |
| 48 | 9·10¹² | 262,544,973,312 | 262,544,973,312 (referee) | 62 (32) | 62 | 0 | solutions=0 | 210 s |

Differences of definition:

- Torres's ℓ count is ⌊(M + ε)/X₁²⌋ + 1, one more than our ⌊U/X₁²⌋. The proof log
  prints his bound, and it equals his published count exactly. The referee's counts equal
  ours.
- The window-hit counts agree exactly with both sources. They use the constant
  ε = 2|c′|/X₁², and they count X of both parities, even X included.
- `summary.py` also reports how many hits lie in the sharper X-dependent window
  ℓX² < M + 2|c′|/X²: 4, 3, 5 and 17. So neither source used that window.
- No hit has F(X) a square.

### Planted solutions (group `planted`)
Replace |c| by M′ = ℓ₀X₀² − δ, keep the same ε (x₁ = 3·10¹⁴), and run the ℓ-loop on a
range around ℓ₀. The hit (ℓ₀, X₀) must be reported for δ = 1 (bottom edge of the window)
and for δ = ⌈ε⌉ − 1 (top edge). It must not be reported for δ = 0 or δ = ⌈ε⌉, just
outside. All 14 cases **PASS**:

| case | ℓ₀ | X₀ | region |
|---|---|---|---|
| small | 1000 | 29892332842205931508 ≈ 2^64.7 | exact (X₀ > 2^64) |
| edge | 672244 | 1152912484413326168 ≈ 2^60.0 | prefilter, just above ℓ_dd |
| mid | 1000000007 | 29892332737582767 ≈ 2^54.7 | prefilter |
| top | ℓ_max = 2482087674302 | X₁ | prefilter, the last ℓ of the range |

In the small cases the range [1, 3000] shows 6 window hits, at ℓ = 10, 40, 160, 250,
640 and 1000. The extra five are exact rescalings of the planted point:
ℓ = ℓ₀t²/s² with X = sX₀/t an integer (4 | X₀), so ℓX² = ℓ₀X₀². They really are in
the window of M′.

### Prefilter + exact vs exact-only (group `agreement`)
ε is multiplied by 10⁵ to make hits dense (4L > W² still holds). The hit list from the
normal run is compared with the hit list from a run that decides every ℓ in GMP
(`FORCE_EXACT=1`):

| range | hits | prefilter passes | result |
|---|---|---|---|
| [672234, 872234] | 163 | 363 | identical, **PASS** |
| [10⁹, 1.01·10⁹] | 202 | 534 | identical, **PASS** |
| [2.4·10¹², 2.4·10¹² + 2·10⁷] | 13 | 25 | identical, **PASS** |

### Deliberately broken variants (`broken.sh`, `broken.txt`)
Built with `-DBROKEN=n`:

| n | bug | caught by |
|---|---|---|
| 1 | ℓ range off by one (ℓ_max never tested) | planted top (δ = 1 and ⌈ε⌉−1) not found; the k = 40 summary reports the coverage gap and `INCOMPLETE` |
| 2 | prefilter margin too small (θ = half the window term, no rounding term) | planted edge, mid and top at the top edge of the window not found; all 3 agreement runs differ |
| 3 | prefilter drops the low word L_l of L | planted edge, mid and top (both edges) not found; all 3 agreement runs differ |
| 4 | residue 0 of P_k(x) + 1 rejected in the pattern | k = 4: only 59124 of 200000 x survive |
| 5 | block offset computed for x₀ + 1 | k = 6: x = 2 lost (the single survivor is a wrong x) |
| 6 | exact step uses ⌊√⌋ instead of ⌈√⌉ | planted small, edge, mid and top at the top edge not found |

All six are caught. A first version of variant 3, which dropped s_l (a plain-double
prefilter), was not caught. The reason is instructive: without s_l the test
d = dist(s_h, ℤ) passes almost everything where s_h ≥ 2^52 (s_h is then an integer). It
is slow, but it lost no planted hit. It was replaced by the more harmful "drop L_l" bug.

### Checkpoint and resume (`resume.sh`, `resume.txt`)
`job/run.sh` is run with K = 44 and x₁ = 5·10¹¹ in two ways: straight through, and
killed after 15 s (with some chunks written) then restarted. The restarted run resumes
with only the missing chunks. Its `summary.txt` is identical to the uninterrupted one
(timing lines excluded). **PASS.**

### Reproducing the controls
On the compute server, from `tests/`, each script pins itself with `taskset -c $CORES`
(default `0-3`) under `nice -n 19` and uses `THREADS` (default 4). The commands are
`./controls.sh build selfcheck sieve small published referee planted agreement`, then
`./broken.sh`, `./rates.sh`, `./resume.sh` and `./controls.sh collect`. Scratch files go
to `tests/work/`. The whole set takes about 25 minutes on 4 cores.

## 10. Running the full k = 52 job

`job/` contains `run.sh`, `search.cpp`, `runge.py` and `summary.py`; the last three are
identical to `src/`. `run.sh`:

1. compiles `search`;
2. writes `out/params.txt` and the proof log `out/proof.txt`. It stops if any check
   fails, or if an existing `out/params.txt` differs;
3. runs `search selfcheck`;
4. runs the full search with `THREADS` threads (default 20) into `out/run/`, resuming
   if chunks exist;
5. writes `out/summary.txt`, which ends with `RESULT k=52 solutions=<n>`.

Rerunning `run.sh` after an interruption resumes. The environment variables `K`,
`X1_SMALL`, `SIEVE_CHUNK` and `ELL_CHUNK` exist only for tests; the defaults are the
k = 52 job.

The full k = 52 job was **not** run here.
