# Erdős #388, case (52, 4): program 2

Question: does P₅₂(x) + 1 = w² have an integer solution with x ≥ 1, where P_k(x) = x(x+1)⋯(x+k−1)?
If it has none, then x(x+1)⋯(x+51) = y(y+1)(y+2)(y+3) has no solution either, because
y(y+1)(y+2)(y+3) = (y² + 3y + 1)² − 1.

This folder holds a complete, checkable search for k = 52 (and, as controls, for k = 4…48),
written independently of program 1. It uses Runge's method as described in `../notes/method.md`:
a sieve for 1 ≤ x ≤ x₁ and an exact loop over an integer ℓ for X ≥ X₁.

The full k = 52 run has **not** been executed here; `job/` is ready for it (see "Running the full job").

## Contents

| Path | What it is |
|---|---|
| `src/runge.gp` | PARI/GP: exact Runge data (Q, D, c, c′, further terms), window bounds, and the exact proof of the enclosure lemma for a given X₁ |
| `src/s388.cpp` | C++17 + GMP: the sieve (`sieve`) and the ℓ-loop (`lloop`), multithreaded, checkpointed |
| `src/summary.py` | Python + gmpy2: checks completeness of all chunks and blocks, re-verifies every window hit and every sieve survivor independently, rechecks the Runge data, writes `summary.txt` |
| `src/lref.py` | independent ℓ-loop reference in Python/gmpy2 (used by the controls only) |
| `src/direct.c` | independent direct evaluation of the sieve conditions (Euler's criterion, no wheel, no tables) |
| `src/brute.py` | brute force: is P_k(x) + 1 a square, for every x ≤ N (gmpy2) |
| `tests/*.sh`, `tests/*.py` | the controls (`tests/run_all.sh` runs them all in order); their outputs are in `tests/out/` |
| `job/` | ready-to-run job: `run.sh` and a copy of the three production sources (`make_job.sh` refreshes the copy and checks the hashes) |

## 1. Reduction

k = 2m with m = 26 (even). Put X = 2x + k − 1, so X is odd and X ≥ k + 1 = 53 for x ≥ 1. The factors
2(x+j), j = 0…k−1, are X − (k−1), X − (k−3), …, X + (k−1); pairing X ± (2i−1) gives

    2^k P_k(x) = ∏_{i=1}^{m} (X² − (2i−1)²),   F(X) := ∏_{i=1}^{m} (X² − (2i−1)²) + 4^m = 2^k (P_k(x) + 1).

So P_k(x) + 1 = w² iff F(X) = Y² with Y = 2^m w. F is monic, even, of degree 2m.

## 2. Runge data (PARI/GP, exact rationals)

`runge.gp` computes the expansion of √F at X = ∞ in two independent ways and requires them to agree:

* as the power series √G(t), G(t) = t^{2m} F(1/t), with PARI's exact series square root (rational coefficients);
* by solving for Q = X^m + q_{m−1}X^{m−1} + … + q₀ coefficient by coefficient so that F − Q² has degree < m (triangular solve).

Then √F = Q(X) + c/X² + c′/X⁴ + …. For k = 52 (log: `tests/out/runge/proof_k52.txt`):

* Q has integer coefficients, **D = 1**; the odd coefficients of √F (X⁻¹, X⁻³, X⁻⁵, X⁻⁷) vanish;
* S = F − Q² has degree m − 2 = 24 and c = lc(S)/2;
* **c = −893551562749223343345132652559085889781760** (|c| ≈ 8.9355·10⁴¹ ≈ 2^139.36; c is an integer);
* **c′ = −2265848319326452260389185487073887048597372928** (≈ −2.27·10⁴⁵), also checked by the formula c′ = s_{m−4}/2 − c·q_{m−2};
* further terms: X⁻⁶: −5743849718009317671941611741154712110292965523456, X⁻⁸: −14557031297734460520152272289248805745841467431583744;
* signs: c < 0 and c′ < 0.

`summary.py` rechecks the same facts in plain Python with exact integers and `Fraction` (it rebuilds F,
checks that F − Q² has degree m − 2 with the stored Q, that D is the common denominator, that c = lc(F − Q²)/2
and that c′ = s_{m−4}/2 − c·q_{m−2}); a control (`tests/out/tamper/`) shows that changing one digit of c, of c′ or
of one coefficient of Q makes the summary refuse to print a result.

For the controls, D = 1 and c, c′ < 0 hold for k = 32, 36, 40, 44, 48 as well (`tests/out/runge/`).

## 3. Enclosure lemma and its proof

Let X₁ = 2x₁ + k − 1 with **x₁ = 10¹⁵**, so **X₁ = 2000000000000051**. Put

    R_hi = Q + c/X²,   R_lo = Q + c/X² + 2c′/X⁴.

**Lemma.** For every real X ≥ X₁: 0 < R_lo(X) < √F(X) < R_hi(X).

*Proof.* Three polynomials with rational (here integer) coefficients are formed exactly in PARI:

    Φ_hi(X)  = X⁴ (R_hi² − F) = −X⁴ S + 2c X² Q + c²            (degree 26, leading coefficient −2c′ > 0)
    Φ_lo(X)  = X⁸ (F − R_lo²)                                     (degree 30, leading coefficient −2c′ > 0)
    Φ_pos(X) = X⁴ R_lo = X⁴ Q + c X² + 2c′                        (degree 30, leading coefficient 1)

For each Φ the script computes the Taylor shift Φ(X₁ + t) exactly and checks that **all its coefficients are
positive**; then Φ(X₁ + t) > 0 for every t ≥ 0, i.e. Φ > 0 on [X₁, ∞). Two further exact certificates are
logged for each polynomial: `polsturm(Φ, [X₁, +oo]) = 0` with Φ(X₁) > 0, and the Fujiwara root bound
(checked as the rational inequalities |a_{n−i}/a_n| < (X₁/2)^i, with the last term halved) lying below X₁.
All three certificates hold for all three polynomials (the Cauchy bound is also printed; it is not needed and is
above X₁). Hence for X ≥ X₁: R_lo > 0 (from Φ_pos), F > R_lo² so √F > R_lo, and R_hi² > F; since
R_hi > R_lo > 0 (c′ < 0), this gives R_hi > √F. Also F > 0 there because X₁ > 2m − 1. ∎

The script ends with `ENCLOSURE_AND_DATA_OK 1` only if every check passes, and `run.sh` stops if it does not.

## 4. Integrality, the window, and one X per ℓ

Let X ≥ X₁ be an integer with F(X) = Y², Y ≥ 0 an integer. Since D = 1, **ℓ := Q(X) − Y is an integer**
(in general ℓ := D·Q(X) − D·Y, and everything below is multiplied by D; the program supports D ≠ 1 this way).
The lemma gives R_lo(X) < Y < R_hi(X), i.e.

    |c|/X² < ℓ < |c|/X² + 2|c′|/X⁴,   so   |c| < ℓX² < |c| + 2|c′|/X² ≤ |c| + ε,   ε := 2|c′|/X₁².

ε is kept as an exact rational (≈ 1.1329·10¹⁵ for k = 52). Because ℓX² is an integer, the window is exactly

    Lo ≤ ℓX² ≤ Hi,   Lo = ⌊|c|⌋ + 1 = 893551562749223343345132652559085889781761,
                     Hi = ⌈|c| + ε⌉ − 1 = 893551562749223343345132653692010049444928.

* **Range of ℓ.** ℓX² ≥ Lo > 0 gives ℓ ≥ 1, and ℓX₁² ≤ ℓX² ≤ Hi gives ℓ ≤ **L = ⌊Hi/X₁²⌋ = 223387890687**.
* **One X per ℓ.** For ℓ ≥ 1 let X(ℓ) = min{X ≥ 1 : ℓX² ≥ Lo}. Any X in the window satisfies X ≥ X(ℓ). If
  X ≥ X(ℓ) + 1, then ℓX² ≥ ℓX(ℓ)² + ℓ(2X(ℓ) + 1) > Lo + 2√(ℓ · ℓX(ℓ)²) ≥ Lo + 2√Lo > Hi, because
  (Hi − Lo)² < 4·Lo (checked exactly in PARI). So the only candidate is X(ℓ), and ℓ is a **window hit** iff
  ℓ·X(ℓ)² ≤ Hi.
* Every window hit is then decided exactly: is F(X(ℓ)) a perfect square (GMP), is X(ℓ) odd (so that it comes from
  an integer x), and if F is a square, does Q(X) − √F equal ℓ. Hits of both parities are recorded.

Consequently every solution with X ≥ X₁ appears as a window hit with F(X) a square, for some 1 ≤ ℓ ≤ L.

**Split and boundary convention.** The sieve covers 1 ≤ x ≤ x₁, i.e. odd X ≤ X₁ (X = X₁ ⟺ x = x₁). The ℓ-loop
covers every integer X ≥ X₁ (both parities). The two ranges overlap at X = X₁, so nothing is missed.

## 5. The ℓ-loop: exact integer arithmetic, no floating point

For each ℓ the program computes an integer X and T = ℓX² exactly and accepts X only after checking

    T ≥ Lo   and   T − ℓ(2X − 1) = ℓ(X − 1)² < Lo,

which characterises X = X(ℓ) uniquely (ℓX² is increasing in X). The window test is then the exact comparison
T ≤ Hi. How X is guessed only affects speed:

* **GMP path** (ℓ < l_fast = 2²⁸, or whenever X ≥ 2⁶²): X(ℓ) = ⌈√⌈Lo/ℓ⌉⌉ with `mpz_cdiv_q_ui` and `mpz_sqrtrem`
  (ℓX² ≥ Lo ⟺ X² ≥ ⌈Lo/ℓ⌉ because X² is an integer). Both inequalities above are re-checked in GMP.
* **Fast path** (ℓ ≥ l_fast): start from X(ℓ−1), guess X = X(ℓ−1) − ⌊X(ℓ−1)/(2ℓ)⌋ (an integer division), compute
  T = ℓX² in unsigned 192-bit arithmetic (three 64-bit limbs, products with `unsigned __int128`), and correct X
  by ±1 steps, updating T by ±ℓ(2X ± 1), until both inequalities hold. If more than 64 steps were needed the
  ℓ is recomputed on the GMP path and counted as a fallback (there were none in any run: the guess is off by at
  most a few units once ℓ ≥ 2²⁸). Bounds: X < 2⁶², ℓ < 2⁴⁰, so ℓX² < 2¹⁶⁴ and ℓ(2X + 1) < 2¹⁰³, with no
  overflow in 192 bits; T ≥ ℓ(2X − 1) always, so the subtraction never underflows.
* At the end of every block, X at the last ℓ is recomputed with GMP and must agree (the program aborts otherwise).
* Each block records the number of ℓ tested, of GMP/fast steps, fallbacks and corrections, and two checksums
  ΣX and Σ(T − Lo) modulo 2⁶⁴ over all ℓ, which the controls compare with the independent Python reference.

`summary.py` re-verifies every window hit with gmpy2 from scratch: it recomputes X(ℓ) from ℓ and Lo, checks
Lo ≤ ℓX² ≤ Hi, recomputes F(X), its squareness and the parity of X.

## 6. The sieve for 1 ≤ x ≤ x₁ = 10¹⁵

**Condition.** For a prime p let A_p = {a mod p : P_k(a) + 1 ≡ 0 or a quadratic residue (mod p)}. If
P_k(x) + 1 = w², then x mod p ∈ A_p for every p. Only primes p > k carry information (for p ≤ k, P_k(x) ≡ 0).

**Primes.** All primes 52 < p < 6000 are ranked by log(|A_p|/p)/log p (reduction per bit of modulus). From the
ranking: a wheel of 4 primes with product W ≤ x₁/4096, then 10 stage-2 primes p ≤ 2048, then 60 stage-3 primes
(tested in order of increasing |A_p|/p). For k = 52 and x₁ = 10¹⁵ (file `plan.txt` of the run):

* wheel 541, 463, 179, 661 (|A| = 265, 231, 100, 325), **W = 29636898077**, 1,989,487,500 allowed classes
  (fraction 0.0671 of all residues);
* stage 2: 521, 367, 839, 397, 1097, 971, 797, 571, 449, 523 (fraction 0.00111);
* stage 3: 60 primes between 163 and 1999 (fraction 7.9·10⁻¹⁸); expected number of survivors for x ≤ 10¹⁵:
  5.9·10⁻⁷.

This set is not the run of consecutive primes after k.

**Organisation** (not a bit-pattern AND over x):

1. *Wheel by CRT.* A class index n ∈ [0, ∏|A_{w_i}|) is decoded in mixed radix into (a₁, …, a₄) ∈ ∏ A_{w_i}
   (a bijection), and r = Σ a_i E_i mod W with E_i ≡ 1 (mod w_i), E_i ≡ 0 (mod w_j), j ≠ i. By the Chinese
   remainder theorem the r obtained are exactly the residues in [0, W) allowed by all wheel primes, each once.
   Every other x is rejected by a wheel prime.
2. *Walking a class.* In class r the program walks x = r + jW for j_lo ≤ j ≤ j_hi with
   j_lo = max(0, ⌈(1 − r)/W⌉), j_hi = ⌊(x₁ − r)/W⌋: exactly the x ∈ [1, x₁] in the class (about 33,700 per class,
   527 words of 64 bits).
3. *Stage 2, index patterns.* For a stage-2 prime q, x mod q ≡ (t + j)·W with t = r·W⁻¹ mod q, so
   x mod q ∈ A_q iff Π_q[(t + j) mod q] = 1, where Π_q[i] = [iW mod q ∈ A_q]. The program stores Π_q as a periodic
   string of 64q bits (q + 1 words, the last equal to the first) and ANDs into the class's bit array the 64-bit
   window starting at bit t′ + 64w, t′ = (t + j_lo) mod q, i.e. word (t′ div 64 + w) mod q shifted right by
   t′ mod 64 and joined with the next word. (The string has period q in bits and q in words, so the word index
   can be reduced mod q.)
4. *Stage 3.* Each surviving x is reduced modulo each stage-3 prime and looked up in A_p, stopping at the first
   failure.
5. *Exact test.* Every x that passes all 74 primes gets an exact test: P_k(x) + 1 is computed in GMP and tested
   with `mpz_perfect_square_p`; `summary.py` repeats the test with gmpy2.

In the sieve loops all residues modulo p are computed with a multiply-high reduction with m = ⌊2⁶⁴/p⌋ + 1; for x < 2⁵⁰ and p < 2¹⁴,
⌊x·m/2⁶⁴⌋ = ⌊x/p + δ⌋ with 0 ≤ δ < x/2⁶⁴ < 1/p, and since the fractional part of x/p is at most 1 − 1/p this is
exactly ⌊x/p⌋. The program refuses x₁ ≥ 2⁵⁰ or p ≥ 2¹⁴.

## 7. Checkpointing and resume

* Sieve: the 1,989,487,500 classes are split into 1024 chunks of consecutive class indices; ℓ-loop: [1, L] is
  split into 417 blocks of 2²⁹ values. Each chunk or block is written to its own file (`out/x/chunk_NNNNNN.txt`,
  `out/l/block_NNNNNN.txt`) through a temporary file, `fsync` and `rename`, so a file is either complete or
  absent. Every file starts with a tag (a hash of all parameters: k, range, primes, Lo, Hi, block size) and ends
  with `end`; on restart, files with the right tag and `end` are skipped.
* `summary.py` checks that the chunk index ranges tile [0, 1989487500) and the blocks tile [1, L] with no gap and
  no overlap, that every file has the right tag, and that the number of ℓ tested is L. If anything is missing it
  writes `INCOMPLETE` instead of the `RESULT` line.
* Threads: environment variable `THREADS` (default 20).

## 8. Controls

All controls ran on the compute server with 4 threads pinned to 4 cores at nice 19. Outputs are in `tests/out/`.

### 8.1 Sieve against brute force and direct evaluation (`tests/sieve_small.sh`, `tests/out/sieve_small/RESULTS.txt`)

For each k the sieve (its own prime plan for that k) is compared with `direct.c` (same primes, but each
condition evaluated from scratch by multiplying the k factors modulo p and Euler's criterion) and with
`brute.py` (exact squareness of P_k(x) + 1 for every x):

| k | N | sieve survivors = direct | exact squares (sieve) | brute-force solutions |
|---|---|---|---|---|
| 4 | 10⁵ | 100000 = 100000 (**every x kept**) | 100000 | 100000 |
| 6 | 10⁶ | 1 = 1 (**x = 2 kept**) | 1 (x = 2) | 1 (x = 2) |
| 8, 10, 12, 16, 20, 24, 28, 32, 52 | 10⁶ | 0 = 0 | 0 | 0 |

The counts after wheel + stage 2 (count, Σx and Σx² mod 2⁶⁴) also agree for every k. All 11 lines PASS.

### 8.2 Sieve machinery at the production geometry (`tests/sieve_direct.sh`, `tests/out/sieve_direct/RESULTS.txt`)

k = 52, compared with `direct.c` on count, Σx, Σx² of the stage-2 survivors and on the list of final survivors:

* wheels with 0, 1, 2 primes (W = 1, 541, 48149) and a 2-prime wheel with short classes, x ≤ 2·10⁸, with 4
  stage-3 primes (thousands of final survivors each);
* **the exact production plan** (x₁ = 10¹⁵, W = 29636898077, 527-word classes) restricted to 40 classes at each
  of four places (indices 0, 7·10⁶, 994743750, 1989487460), with the production 60 stage-3 primes and with only 8
  (so that final lists are non-empty): `direct.c` walks the same classes x = r + jW up to 10¹⁵;
* the production plan on the top range 999999700000001 ≤ x ≤ 10¹⁵.

All 13 comparisons PASS.

### 8.3 ℓ-loop against the independent Python reference (`tests/lloop_reference.sh`, `tests/out/lloop_reference/RESULTS.txt`)

`lref.py` computes X(ℓ) = ⌈√⌈Lo/ℓ⌉⌉ with gmpy2 for every ℓ. Compared: number of ℓ, ΣX and Σ(ℓX² − Lo) mod 2⁶⁴,
the final X and the full hit list; in addition the program must report 0 fallbacks.

| range of ℓ (k = 52) | window | hits | result |
|---|---|---|---|
| 1 … 3·10⁶ (GMP path) | real | 0 | PASS |
| 2²⁸ ± 2·10⁶ (switch GMP → fast) | real | 0 | PASS |
| 10⁹ … +4·10⁶ | real | 0 | PASS |
| 5·10¹⁰ … +4·10⁶ | real | 0 | PASS |
| L − 4·10⁶ … L | real | 0 | PASS |
| 10¹¹ … +2·10⁶ | Hi = Lo + 10²⁴ | 3345 | PASS |
| L − 2·10⁶ … L | Hi = Lo + 10²⁴ | 2239 | PASS |
| 1 … 3·10⁵ | Hi = Lo + 10³⁰ | 300000 | PASS |
| 2²⁸ ± 5·10⁵ | Hi = Lo + 10³⁰ | 1000001 | PASS |

### 8.4 Planted solutions (`tests/planted.py`, `tests/out/planted/RESULTS.txt`)

|c| is replaced by M′ = ℓ₀X₀² − δ with X₀ = ⌊√(|c|/ℓ₀)⌋, i.e. Lo′ = M′ + 1 and Hi′ = M′ + E with the real window
size E = 1132924159663168, and the production loop is run on a range of ℓ around ℓ₀. For δ ∈ {1, E/2, E} the
loop must report exactly (ℓ₀, X₀) with offset ℓ₀X₀² − Lo′ = δ − 1; for δ = 0 (ℓ₀X₀² = M′, not strictly above)
and δ = E + 1 (just above Hi′) it must not report ℓ₀. Eight positions: ℓ₀ = 3 (X₀ = 545756833137623464346 > 2⁶⁴),
ℓ₀ = 12345 (X₀ > 2⁶²), ℓ₀ = 2²⁸ (first fast-path ℓ), 987654321, 123456789012, the first and the last ℓ of a
block, and ℓ₀ = L (X₀ = 2000000000001369, next to X₁). **40 of 40 PASS.** (For ℓ₀ = 3 the loop also reports
(12, X₀/2) and similar points, which have exactly the same ℓX² and are genuine hits of the artificial window.)

### 8.5 Full runs with published parameters (`tests/full_controls.sh`, `tests/referee_params.sh`, `tests/out/full/`)

Each is a complete run of `job/run.sh` (Runge data, enclosure proof, sieve, ℓ-loop, summary).

| k | x₁ | ℓ tested (ours) | published ℓ | window hits (ours) | published candidates | sieve survivors | result |
|---|---|---|---|---|---|---|---|
| 32 | 10⁹ | 10,343 | – | 0 | – | 0 | no solution |
| 36 | 2·10¹⁰ | 128,835 | – | 0 | – | 0 | no solution |
| 40 | 4·10¹¹ | 1,987,518 | – | 0 | – | 0 | no solution |
| 44 | 5·10¹¹ | 9,523,819,742 | 9,523,819,743 | **16** | 16 | 0 | no solution |
| 48 | 1.8·10¹³ | 65,636,243,328 | 65,636,243,329 | **8** | 8 | 0 | no solution |
| 44 | 4.5·10¹¹ (referee) | 11,757,802,150 | 11,757,802,150 | **19** | 19 | 0 | no solution |
| 48 | 9·10¹² (referee) | 262,544,973,312 | 262,544,973,312 | **62** | 62 | 0 | no solution |

Differences of definitions. Our ℓ range is 1 ≤ ℓ ≤ ⌊Hi/X₁²⌋ with Hi = ⌈|c| + ε⌉ − 1 the largest integer below
|c| + ε; in all these cases this equals ⌊(|c| + ε)/X₁²⌋, and Torres's count ⌊(M + ε)/X₁²⌋ + 1 is one more (the
extra ℓ has ℓX₁² > |c| + ε, so it cannot be in the window). The referee's counts coincide with ours. Our window hits count every ℓ whose X(ℓ) lands in the window,
of either parity, with ε = 2|c′|/X₁²; the candidate counts agree exactly in all four published cases, so the
definitions agree at least on these instances. In every hit F(X) is not a square (re-verified with gmpy2). For k = 32, 36, 40
the published x_max values (Martínez Llinares) are used as x₁.

### 8.6 Deliberately broken variants (`tests/broken.sh`, `tests/out/broken/RESULTS.txt`)

Each variant is the production source compiled with one `-D` flag.

| Variant | Bug | Caught by |
|---|---|---|
| `BROKEN_WINDOW_STRICT` | window test ℓX² < Hi instead of ≤ Hi | planted δ = E (8 FAIL) |
| `BROKEN_NO_CORRECTION` | fast path uses the guessed X without the ±1 corrections | end-of-block GMP check aborts (`FATAL final X disagrees with GMP`) in the reference and planted controls |
| `BROKEN_LO_PLUS_ONE` | lower bound off by one (ℓX² > Lo instead of ≥ Lo) | planted (24 FAIL: δ = 1 not reported, offsets shifted for δ = E/2, E), reference checksums (9 FAIL) |
| `BROKEN_TRUNC128` | ℓX² truncated to 128 bits | reference (7 FAIL: every fast ℓ falls back). The fallback to GMP keeps the results exact, which is why the reference control also requires 0 fallbacks |
| `BROKEN_PHASE` | stage-2 phase r mod q instead of r·W⁻¹ mod q | small-k sieve (10 FAIL, x = 2 lost for k = 6), direct comparisons (9 FAIL) |
| `BROKEN_ZERO` | P_k(x) + 1 ≡ 0 (mod p) treated as a non-residue | small-k sieve (11 FAIL; k = 4 keeps only 29214 of 100000) |

`BROKEN_WINDOW_STRICT` passes the reference control (no hit lies exactly on Hi there), and `BROKEN_TRUNC128` passes
the planted control thanks to the exact fallback; both are caught by the other control, as listed.

### 8.7 Resume (`tests/resume.sh`, `tests/out/resume/RESULTS.txt`)

`tests/resume.sh` runs the complete k = 48 job (x₁ = 1.8·10¹³) and kills its whole process group twice: once
during the sieve (after 300 of the 1024 chunk files had been written) and once during the ℓ-loop (after 40 of the
123 block files). After the second kill `summary.py` refuses to give a result (`INCOMPLETE k=48`, listing the 83
missing blocks). A third start skips the finished chunks and blocks, finishes the rest, and its `summary.txt`
equals the summary of the uninterrupted k = 48 run line for line, apart from the CPU-time lines: **PASS**. (The
first comparison recorded in `RESULTS.txt` failed only because the uninterrupted summary had been written by an
earlier `summary.py` without the line of the Runge recheck; after regenerating the reference summaries with
`tests/resummarize.sh` the comparison passes.)

### 8.8 Tampered Runge data (`tests/tamper.sh`, `tests/out/tamper/RESULTS.txt`)

On the complete k = 44 run, changing c or c′ by one unit, or the coefficient of X¹⁰ in Q by 2, in `params.txt`
makes `summary.py` report `INCOMPLETE` (the independent recheck fails; for c and c′ also the consistency of Lo, Hi
and ε with c and c′). The untouched data give `RESULT k=44 solutions=0`.

## 9. Rates and the estimate for k = 52 (`tests/rates.sh`, `tests/out/rates/RESULTS.txt`)

Measured on the compute server (AMD EPYC 7502P, Zen 2), 4 threads pinned to 4 cores at nice 19, with the
production k = 52 parameters:

* **Sieve:** 24 of the 1024 chunks (the first 12 and the last 12): 6.13 s per chunk per thread, i.e. 0.093 ns per
  class candidate, or about 0.006 ns per integer x because the wheel discards 93 % of the classes. Whole sieve for
  x ≤ 10¹⁵: **1.74 CPU-h**.
* **ℓ-loop:** 10 of the 417 blocks (0, 1, 100, 101, 200, 201, 300, 301, 415, 416): 10.3–13.3 ns per ℓ on the fast
  path (mean 10.8 ns); block 0, which holds the 2²⁸ − 1 GMP steps, takes 68 s (about 250 ns per GMP step). Whole
  loop for 1 ≤ ℓ ≤ L: **0.69 CPU-h**.
* The complete k = 48 runs agree with these per-thread rates (ℓ-loop 10.1 ns per ℓ over 6.56·10¹⁰ values).

**Estimate for the full k = 52 run:** about 2.4 CPU-h in total. With 20 threads on 20 free cores: sieve
≈ 1024 × 6.13 s / 20 ≈ 5.2 min, ℓ-loop ≈ (416 × 5.7 s + 68 s) / 20 ≈ 2.1 min (block 0 alone, 68 s, is shorter than
that phase), plus about 10 s for compiling, PARI and the summary: **about 7–8 minutes of wall time**, and about
15 minutes if each thread only gets half a core. Memory: a few MB. Expected final sieve survivors: 5.9·10⁻⁷.
The heuristic E·√L/√|c| for the number of window hits gives 0.6 for k = 52 (for comparison it gives 7.8 and 62.7
for the two k = 48 runs, observed 8 and 62, and 34 and 47 for the two k = 44 runs, observed 16 and 19); each hit
costs one exact evaluation of F.

## 10. Running the full job

    bin/job submit <name> problems/388/second/job      (or: cd job && THREADS=20 ./run.sh)

`run.sh` compiles `s388`, computes the Runge data and the enclosure proof with PARI (stops if
`ENCLOSURE_AND_DATA_OK` is not 1), runs the sieve for 1 ≤ x ≤ 10¹⁵ and the ℓ-loop for 1 ≤ ℓ ≤ L with `THREADS`
threads (default 20), and writes `out/summary.txt`: k, x₁, X₁, D, c, |c|, c′, ε, Lo, Hi, L, the ℓ range and the
number of ℓ tested, every window hit with its exact tests (program and gmpy2), the sieve plan, the numbers of
class candidates and survivors, every final sieve survivor with its exact test, the list of solutions, and finally
`RESULT k=52 solutions=<n>` (or `INCOMPLETE k=52` with the list of problems). Rerunning `run.sh` resumes: the
parameters are reused, finished chunks and blocks are skipped, leftover temporary files are deleted. Other
`K`, `X1` and `OUTDIR` can be given in the environment (that is how the controls in 8.5 were run). Memory use is a
few MB per thread; the output directory holds about 1,450 small files (under 3 MB).

Requirements: g++ with C++17, GMP, PARI/GP (2.15 used), python3 with gmpy2.
