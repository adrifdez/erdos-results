# Erdős Problem #1200 — Exact Values of $\mu(N)$ for $79 \le N \le 100$

**Status:** Partial finite computational advance (11 new exact optimal values for $90 \le N \le 100$, together with independent dual-engine confirmation of $79 \le N \le 89$ and the $65 \le N \le 78$ baseline). This does **not** prove or disprove Erdős Problem #1200 (the Erdős–Ruzsa prime-covering conjecture $\limsup \mu(N) < \infty$ remains open).

## Problem Statement

For $N \ge 2$, define
$$\mu(N) = \min \left\{ \sum_{p \in P} \frac{1}{p} : P \subseteq \{p \le N \text{ prime}\},\; \exists (a_p)_{p \in P} \text{ with } [1, N] \subseteq \bigcup_{p \in P} (a_p + p\mathbb{Z}) \right\}$$
(and $\mu(N) = \infty$ if no such covering exists). As established in the Erdős Problem a Day working report (July 2026), Erdős Problem #1200 is equivalent to $\limsup_{N \to \infty} \mu(N) < \infty$.

## Prior Work & New Exact Range ($90 \le N \le 100$; Confirmation of $79 \le N \le 89$)

- **Erdős Problem a Day working report (July 2026):** Exact $\mu(N)$ for $N \le 40$.
- **Fernando Moreno Ruiz (`erdos-1200-covering-values`, verified 22 Dec 2026):** Extended exact $\mu(N)$ to $N \le 64$.
- **backlands420 (`erdos-1200-mu-65-78`, verified 24 Dec 2026):** Extended exact $\mu(N)$ to $65 \le N \le 78$ (14 new exact values).
- **David Balsa (`erdos-1200-mu-upper-bounds-79-90`, Dec 2026):** Published explicit upper bounds (not proved optimal) for $79 \le N \le 90$.
- **Earlier EPAD reader submission (Dec 2026):** Shortly before this submission, another reader submitted exact values of $\mu(N)$ for $79 \le N \le 89$ on Erdős Problem a Day with the same values found here.
- **This repository:**
  1. Reproduces **all 14 baseline exact values $65 \le N \le 78$** identically (exact same reduced fractions, omitted primes, and maximal-set counts).
  2. **Independently confirms all 11 exact values for $79 \le N \le 89$** (matching the earlier reader submission on Erdős Problem a Day) and establishes **11 new exact values of $\mu(N)$ for $90 \le N \le 100$**, certified by two independent C++ exact-cover engines.
  3. **Strictly beats David Balsa's upper bounds at all ten values $81 \le N \le 90$** (in particular confirming optimal $\{2, 11\}$-omitted coverings for $83 \le N \le 86$ with $\mu(N) = 1.190362876733\dots < 1.20$, and for $89 \le N \le 94$ and $97 \le N \le 99$).

## Exact Table ($79 \le N \le 100$)

| $N$ | $\mu(N)$ (12 d.p.) | Exact rational fraction | Maximal sets checked | Primes $\le N$ omitted |
|---:|---:|---|---:|---|
| 79 | 1.210400245459 | `114548176946766720647130812564/94636610804137438467620133945` | 43,348 | 2, 17 |
| 80 | 1.210400245459 | `114548176946766720647130812564/94636610804137438467620133945` | 43,348 | 2, 17 |
| 81 | 1.210400245459 | `114548176946766720647130812564/94636610804137438467620133945` | 43,348 | 2, 17 |
| 82 | 1.216592195924 | `103014776663196469933403026942/84674862298438760734186435635` | 43,068 | 2, 19 |
| 83 | 1.190362876733 | `14450167507691566345460227108669/12139296167694356879801091726945` | 84,077 | 2, 11 |
| 84 | 1.190362876733 | `14450167507691566345460227108669/12139296167694356879801091726945` | 84,077 | 2, 11 |
| 85 | 1.190362876733 | `14450167507691566345460227108669/12139296167694356879801091726945` | 84,077 | 2, 11 |
| 86 | 1.190362876733 | `14450167507691566345460227108669/12139296167694356879801091726945` | 84,077 | 2, 11 |
| 87 | 1.222448438230 | `9602135297385775252179477576757/7854838696743407392812471117435` | 81,404 | 2, 17 |
| 88 | 1.222448438230 | `9602135297385775252179477576757/7854838696743407392812471117435` | 81,404 | 2, 17 |
| 89 | 1.201598831789 | `1298204204352243761625761304398486/1080397358924797762302297163698105` | 156,929 | 2, 11 |
| 90 | 1.201598831789 | `1298204204352243761625761304398486/1080397358924797762302297163698105` | 156,929 | 2, 11 |
| 91 | 1.201598831789 | `1298204204352243761625761304398486/1080397358924797762302297163698105` | 156,929 | 2, 11 |
| 92 | 1.201598831789 | `1298204204352243761625761304398486/1080397358924797762302297163698105` | 156,929 | 2, 11 |
| 93 | 1.201598831789 | `1298204204352243761625761304398486/1080397358924797762302297163698105` | 156,929 | 2, 11 |
| 94 | 1.201598831789 | `1298204204352243761625761304398486/1080397358924797762302297163698105` | 156,929 | 2, 11 |
| 95 | 1.239876343751 | `775534231526363790244328226949774/625493207798567125543435200035745` | 150,895 | 2, 19 |
| 96 | 1.239876343751 | `775534231526363790244328226949774/625493207798567125543435200035745` | 150,895 | 2, 19 |
| 97 | 1.211908110140 | `127006205181092442640001143690351247/104798543815705382943322824878716185` | 289,870 | 2, 11 |
| 98 | 1.211908110140 | `127006205181092442640001143690351247/104798543815705382943322824878716185` | 289,870 | 2, 11 |
| 99 | 1.211908110140 | `127006205181092442640001143690351247/104798543815705382943322824878716185` | 289,870 | 2, 11 |
| 100 | 1.243993671637 | `84356234019925671527128549547986091/67810822468985836022150063156816355` | 280,447 | 2, 17 |

*(Note: Residue witnesses in `data/exact_65_100.txt` use 0-indexed $[0, N-1]$, which is shift-invariant to $[1, N]$ via $a_p \mapsto (a_p + 1) \bmod p$.)*

### Comparison Against Prior Upper Bounds ($79 \le N \le 90$)

| $N$ | Prior upper bound (David Balsa) | New **exact** $\mu(N)$ | Status |
|---:|---|---|---|
| 79–80 | 1.210400245459 (omit `2, 17`) | **1.210400245459** (omit `2, 17`) | Proved exact |
| 81 | 1.225745514002 (omit `2, 23`) | **1.210400245459** (omit `2, 17`) | **Strictly improved & proved exact** |
| 82 | 1.225745514002 (omit `2, 23`) | **1.216592195924** (omit `2, 19`) | **Strictly improved & proved exact** |
| 83–85 | 1.222448438230 (omit `2, 17`) | **1.190362876733** (omit `2, 11`) | **Strictly improved & proved exact** |
| 86 | 1.228640388695 (omit `2, 19`) | **1.190362876733** (omit `2, 11`) | **Strictly improved & proved exact** |
| 87–88 | 1.228640388695 (omit `2, 19`) | **1.222448438230** (omit `2, 17`) | **Strictly improved & proved exact** |
| 89–90 | 1.233684393287 (omit `2, 17`) | **1.201598831789** (omit `2, 11`) | **Strictly improved & proved exact** |

## Dual Independent Exact Verification

Since the 25th primorial $\prod_{p \le 97} p = 2.30556796\ldots \times 10^{37} < 2^{128}$, every reciprocal sum $\sum_{p \in P} 1/p$ up to $N = 100$ is compared with **exact 128-bit integer arithmetic (zero floating-point rounding)**. Two completely independent 4-threaded C++ exact-cover engines were run across all 22 values $79 \le N \le 100$ (independently confirming $79 \le N \le 89$ and establishing the new range $90 \le N \le 100$) and agree 100%:

1. `src/engine_a_1200.cpp` — Ascending-prime branch-and-bound with dynamic max-coverage pruning + exact large-prime ($p > N/2$) vertex-disjoint pair matching (`88 s` for $65 \le N \le 100$).
2. `src/engine_b_1200.cpp` — Descending-prime Knuth Algorithm X (element-driven MRV branching on uncovered $x \in [0, N-1]$ and slack-based unit propagation, zero large-prime special-casing; `48 s` for $79 \le N \le 100$, `ALL_ENGINE_B_VERIFIED_PASS`).

## Fast Deterministic Verifier (`verify.py`)

```sh
python3 verify.py              # Instant deterministic check (< 2 s, stdlib only)
python3 verify.py --self-test  # Control + 3 planted-fault negative controls
```

`verify.py` checks every optimal covering witness for $65 \le N \le 100$ (all 36 values), recomputes exact reduced rational fractions via `fractions.Fraction`, verifies all 14 baseline exact values ($65 \le N \le 78$) and strict improvements at $81 \le N \le 90$, independently recounts exact inclusion-maximal subsets below $\mu(N)$ in pure Python for $N = 65..82$, and passes 3 planted-fault negative controls.
