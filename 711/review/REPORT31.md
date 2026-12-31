# Referee report: Erdős problem 711, claim M(31) = 76

Date: 2026-12-31. Referee: an AI model (Claude, Anthropic), working alone, without reading any code, data or notes of the authors of the claims. No human has reviewed this report. It continues `REPORT.md` (n = 29, 30) and reuses its program, lemmas and controls; only what is new is written out here.

Inputs read: `problems/711/review/claims31.md`, and from before `problems/711/SPEC.md` and `problems/711/novelty_pre.md`. Nothing else in `problems/711/` and nothing on the compute machine outside the referee's own folder was read.

Files (this folder): `crt711.c` (version 2, used here), `crt711_v1.c` (version 1, which produced every result in `REPORT.md`), `brute711.c`, `check711.py`, `analyze.py`, `analyze31.py`, the drivers `main31.sh`, `main31b.sh`, `main31_wait_launch.sh`, `main31_restart_cleanup.sh`, `side31.sh`, `brute31_ranges.txt`, `controls2.txt`, `v2_controls.sh`, `v2_pub.sh`, `v2_broken.sh`, and the data in `data31/` (per-chunk logs and lists, `full31_t74_final.txt` with all 653 752 starts, analyses, brute-force output).

Claims checked (`claims31.md`):

1. n = 31, t = 74: exactly 653 752 starts a ∈ [0, Λ) give a deficient W_74(a). First 68 972 126, last 72 201 707 474 601. Each of the 8 ranges of Λ/8 = 9 025 222 055 850 starts holds 81 719. The set is symmetric under a ↦ 1 − 74 − a (mod Λ). Every one has the obstacle {25, 26, 27, 28, 29, 31}, whose multiples occupy 5 positions.
2. n = 31, t = 75: no deficient start.
3. Hence M(31) = 76.

## 1. Definitions

As in `REPORT.md` §1: open interval, distinct and positive representatives, f(n, m) = 2 + max{t : W_t(m+1) deficient}, so M(31) = 76 iff some W_74(a) is deficient and no W_75(a) is. Period Λ(31) = 2^4·3^3·5^2·7·11·13·17·19·23·29·31 = 72 201 776 446 800 = 31·Λ(29) (checked in Python; the program prints the same value). Reflection x ↦ −x: W_t(a) is deficient iff W_t(1 − t − a) is; 1 − 74 − 68 972 126 ≡ 72 201 707 474 601 (mod Λ), so the claimed first and last starts are reflections of each other. Λ/8 = 9 025 222 055 850 exactly. No flaw found in these.

## 2. Program for n = 31

### 2.1 Lemma 1 at n = 31

The primes p with 2p > 31 are P = {17, 19, 23, 29, 31}. Each divides no other modulus ≤ 31, and p² > 31. The base B = {1, …, 31} \ P has 26 moduli and lcm(B) = 2^4·3^3·5^2·7·11·13 = 10 810 800 (as for n = 29, 30: 31 adds no prime power to B, and 2^5, 3^4, 5^3, 7^2 are all > 31). So Λ(31) = 10 810 800 · 17·19·23·29·31. Lemma 1 of `REPORT.md` holds unchanged. The program enumerates a' ∈ [0, 10 810 800), then the offsets of 17, 19 and 23 by augmentation (Lemmas 3, 4), and treats the pair (29, 31) with Lemma 5. This is 8.0·10¹⁰ pair steps per length.

### 2.2 Change: a faster exact treatment of Lemma 5(c) (version 2)

With the first version a full sweep at n = 31 would have cost about 48 CPU-hours (16 ms per a', measured), above the budget. Almost all of that time went into case (c) of Lemma 5, where the program augments u and recomputes R. Version 2 (`crt711.c`; version 1 is kept as `crt711_v1.c`) adds three sufficient conditions for goodness, checked before the exact test. They are proved below, are only ever used to declare a window good, and every pair that fails all three still goes to the exact test of Lemma 5(c).

Setting as in Lemma 5: H with a covering matching M, F the free positions. For a matched position y write D(y) = N(M⁻¹(y)) ∩ F, the free neighbours of the modulus sitting on y.

**Lemma 7.** H + u + v has a covering matching if one of these holds:
(i) N_u ∩ F contains some x, and some matched y ∈ N_v has D(y) ⊄ {x};
(ii) the same with u and v exchanged;
(iii) there are matched x ∈ N_u and y ∈ N_v with x ≠ y, D(x) ≠ ∅, D(y) ≠ ∅ and |D(x) ∪ D(y)| ≥ 2.

*Proof.* (i) Take z ∈ D(y), z ≠ x. Move the modulus on y to z (z is free and z ≠ x), put v on y and u on x. (ii) The same. (iii) D(x) and D(y) are nonempty and are not the same single position, so there are z_1 ∈ D(x), z_2 ∈ D(y) with z_1 ≠ z_2. The moduli on x and on y are different (x ≠ y). Move them to z_1 and z_2 (free, hence different from x and y), then put u on x and v on y. ∎

Listing of case (c): the pairs with both u and v addable and |(N_u(o_1) ∪ N_v(o_2)) ∩ F| ≤ 1. For o_1 with N_u ∩ F = ∅ these are the addable o_2 with |N_v ∩ F| ≤ 1. For o_1 with N_u ∩ F = {x} they are the addable o_2 with N_v ∩ F = ∅, plus o_2 = x mod q_2 if N_v(o_2) ∩ F = {x} (x lies in only one class mod q_2). This is exactly case (c), with nothing left out. The lists of matched positions used in Lemma 7 are capped at 4 per class (a class has at most 4 positions in all runs). A cap can only make the test weaker, never wrong.

Regression of version 2 against version 1 (every run below is version 2 unless marked):

- version 2 with `-q 0` (Lemma 7 off), `-q 1` (Lemma 7 with a plain double loop) and `-q 2` (default, indexed lists): same counts on n = 31, t = 74, a' ∈ [0, 300) and on n = 29, t = 68, a' ∈ [0, 20 000) (646 in the second). Exact augmentations went down by a factor of about 200, and time from 5.0 s to 2.1 s for the first range;
- small sweep, brute force against version 2 for every n ≤ 16 and t ≤ M(n)+1: 273 of 273 agree;
- n = 17 (t = 26…35) and n = 18 (t = 27…36), brute force against `-f 0…3`: 80 of 80 agree;
- n = 19, t = 36…39, `-f 0…4`: 892, 572, 264, 0 in every decomposition; n = 20, t = 41: 286; n = 21, t = 40: 572; n = 22, t = 46: 1248 (all equal to brute force from `REPORT.md`);
- published table n = 13…28: all 16 counts at t = M − 2 and all 16 zeros at t = M − 1 again (2312, 2000, 1716, 3021, 32, 40 252, 264, 286, 286, 624, 1664, 11 596, 2652, 19 380, 1292, 41 344). The n = 27 and n = 28 lists are identical to the version-1 lists, hence to the published fine controls;
- n = 29, t = 68 with version 2 on half of the a' range ([0, 5 405 400), 4 chunks): 63 954 deficient starts, the same set as the version-1 list restricted to those a'. The other half was stopped to free a thread for the n = 31 sweep;
- broken variants of Lemma 7 must change control counts: `-b 3` drops "⊄ {x}" in (i)/(ii) (allows z = x) and `-b 4` drops "x ≠ y" in (iii).

| control | correct | `-b 3` | `-b 4` |
|---|---|---|---|
| n = 13, t = 23 | 2312 | 2311 | 2312 |
| n = 17, t = 32 | 32 | 32 | 32 |
| n = 18, t = 33 | 40 252 | 40 251 | 40 252 |
| n = 19, t = 38 | 264 | 264 | 237 |
| n = 22, t = 47 | 624 | 624 | 606 |
| n = 23, t = 50 | 1664 | 1516 | 1664 |
| n = 24, t = 50 | 11 596 | 11 212 | 11 453 |
| n = 25, t = 56 | 2652 | 2652 | 2652 |
| n = 26, t = 59 | 19 380 | 19 380 | 19 380 |

Both broken rules are caught by the controls (`-b 3` in 4, `-b 4` in 3 of the 9). The old broken variants `-b 1` and `-b 2` (`REPORT.md` §3.4) still apply.

### 2.3 Running and resuming

`main31.sh` writes the job list `main31/joblist.txt`: first [10 810 728, 10 810 800), then 200 chunks of 27 027 values of a' covering [0, 5 405 400), then 200 chunks covering [5 405 400, 10 810 728). The tiny chunk plus the first half contain one a' of every reflection pair, so the first half alone already decides the sweep through the reflection lemma (pairs a' ↔ (−73 − a') mod Λ'; there is no fixed point, since 2a' ≡ −73 has no solution mod the even Λ'). Part of the second half was run as well (§3.1), so there the symmetry is checked and not only assumed. The driver `main31b.sh` takes a chunk only by creating `main31/claim_<lo>` with mkdir, which is atomic, and writes the log only when the chunk is complete, so several drivers can run at once and a stopped sweep resumes by rerunning the driver (after `main31_restart_cleanup.sh` removes the claims of unfinished chunks). When the referee switched from the first driver to this one, five extra chunks ran for about one minute beside the five already running (11 processes on the 8 allowed cores, against the 6 allowed). They were killed and their partial files deleted, and those chunks were run again from scratch.

## 3. Results at n = 31, t = 74

### 3.1 The sweep

Free primes 17, 19, 23 (enumerated) and 29, 31 (Lemma 5 and Lemma 7). No base graph was ever deficient.

- The **representative half** is complete: a' ∈ [0, 5 405 400) ∪ [10 810 728, 10 810 800), 201 chunks. It gives 326 876 deficient starts.
- **Reflection lemma:** every a ∈ [0, Λ) has itself or its reflection 1 − 74 − a in this half. So the full set of deficient starts is L ∪ refl(L), where L is the list of the half. This set has **653 752** elements, 2·326 876 (no start of the half is the reflection of another).
- **Second half (check of the symmetry, not used for the count):** 23 chunks of the other half were also finished: a' ∈ [5 405 400, 6 027 021), 621 621 values of a', 5.7 % of the period, with 37 145 deficient starts. The rest of the second half was stopped at the end because the cores were shared (§5); `main31b.sh` would resume it. In every chunk the deficient starts found are exactly the reflections predicted from the first half.

### 3.2 Claim 1

From the 653 752 starts:

- count 653 752: **agrees**;
- first 68 972 126, last 72 201 707 474 601: **agree**;
- 8 ranges of 9 025 222 055 850 starts: 81 719 in each: **agrees**;
- closed under a ↦ 1 − 74 − a (mod Λ): yes. This follows from the reflection lemma, and is also checked directly on the second-half chunks (above) and by brute force (below);
- obstacle: {25, 26, 27, 28, 29, 31} has its multiples in exactly 5 positions in all 653 752 windows: **agrees**;
- **plain Python** (`check711.py`, independent matching from the definition) on all 653 752 windows: all deficient. The minimal obstacle it extracts is {25, 26, 27, 28, 29, 31} in every case;
- 81 720 windows W_75(a) and W_75(a − 1), for every 16th deficient a, are good with an explicit SDR verified in Python. Example for the first start, W_75(68 972 126): 1:68972126, 2:68972128, 3:68972130, 4:68972132, 5:68972135, 6:68972136, 7:68972127, 8:68972144, 9:68972139, 10:68972140, 11:68972134, 12:68972172, 13:68972137, 14:68972162, 15:68972160, 16:68972192, 17:68972145, 18:68972166, 19:68972147, 20:68972180, 21:68972169, 22:68972156, 23:68972170, 24:68972184, 25:68972200, 26:68972150, 27:68972175, 28:68972176, 29:68972179, 30:68972190, 31:68972148. W_74(68 972 126) is deficient: S = {25, 26, 27, 28, 29, 31} has its multiples at offsets 22, 24, 49, 50, 53 only. The last start behaves the same way (offsets 20, 23, 24, 49, 51; W_75 at 72 201 707 474 601 and 72 201 707 474 600 good).

### 3.3 Claim 2 (t = 75)

By Lemma 6 of `REPORT.md`, every deficient W_75(a) needs a and a + 1 to be deficient at t = 74. The 653 752 starts contain no two consecutive residues (smallest gap 82 939 975, wrap-around included), so no W_75(a) is deficient. **Agrees.** There was no direct sweep at t = 75 (it would cost as much as the t = 74 sweep). Brute force at t = 75 on two ranges finds nothing (below).

### 3.4 Brute force at n = 31

`brute711` (Kuhn's algorithm on all 31 moduli for every window, no CRT) on 7 ranges of 4·10⁸ starts (2.8·10⁹ windows):

| t | range start | found | expected from the sweep | identical |
|---|---|---|---|---|
| 74 | 0 | 4 (includes 68 972 126) | 4 | yes |
| 74 | 10 000 000 000 000 | 4 | 4 | yes |
| 74 | 37 000 000 000 000 | 4 | 4 | yes |
| 74 | 55 555 555 555 555 | 4 | 4 | yes |
| 74 | Λ − 4·10⁸ | 4 (includes 72 201 707 474 601) | 4 | yes |
| 75 | 0 | 0 | 0 | yes |
| 75 | Λ − 4·10⁸ | 0 | 0 | yes |

9 of the 20 starts found by brute force have a' in the second half. In the sweep's set these come only from the reflection, so brute force checks the reflection step directly.

### 3.5 Claim 3

D_74 ≠ ∅ and D_75 = ∅, so M(31) = 74 + 2 = 76. **Agrees.**

## 4. Times

Each chunk prints its elapsed time (monotonic clock). On cores shared with other jobs this is an upper bound on its CPU time: the processes got 43–88 % of a core.

| work | elapsed process-seconds |
|---|---|
| n = 31, t = 74 sweep, 224 chunks (201 of the representative half, 23 of the other) | 71 192 |
| version-2 controls: table n = 13…26 (242), broken variants (245), comparisons n = 17, 18, 19 (454 for `crt711`; brute-force part small), small sweep (about 60) | about 1000 |
| version 2 on n = 27, 28 (4 runs) | 635 |
| version-2 regression n = 29, t = 68, 4 chunks | 1730 |
| brute force n = 31, 7 ranges of 4·10⁸ (one after another on one thread) | about 5640 |
| **total** | **about 80 000 (≈ 22 process-hours, at most 22 CPU-hours)** |

Wall time about 4 h (at most 6 of the referee's processes at a time, except for the one-minute slip in §2.3). The chunk time rose from about 210 s at the start to 450–700 s when other jobs filled cores 0–7. Python on the coordinating machine took about 8 min for the check of all 653 752 windows and the 81 720 windows of length 75, plus 2 × 33 s for the reflection analysis.

## 5. Weak points

- Everything at n = 31 rests on one decomposition (free primes 17, 19, 23 | 29, 31) of one program in its version 2. There was no second decomposition at n = 31 (no budget). Against this: version 2 reproduces every earlier control and the version-1 lists; its new step (Lemma 7) only ever declares goodness and is proved; both broken forms of Lemma 7 are caught by the controls; brute force agrees on 7 ranges; and Python confirms every listed window.
- The t = 75 claim is decided through Lemma 6 from the complete t = 74 set, not by a sweep at t = 75.
- The count uses the reflection lemma for the half that was not swept. The lemma is elementary (x ↦ −x), and was checked on every finished chunk of the second half and on 9 brute-force starts.
- The compute cores 0–7 were shared with other heavy jobs. Times per chunk rose from about 210 s to 450–700 s, which is why the second half was not finished.

## 6. Verdict

All three claims are reproduced: 653 752 deficient windows at t = 74, with the stated first and last starts, 81 719 per eighth, reflection symmetry and the obstacle {25, 26, 27, 28, 29, 31} on 5 positions in every one; none at t = 75; M(31) = 76.

VERDICT: NO REFUTATION FOUND


