# Erdős #352, program 2: exact f(N) by bounding-box normalisation

Written without seeing the first program (`../first/`), its prototype or the verification code of the Erdős Problem a Day site. The only sources read were Koizumi's note (the definition and Theorem 2), the #352 report on erdosproblemaday.com (the table of f(1..26)) and Kitamura's witness table (lower bounds for N ≤ 40), the last two only as data to compare with.

## Definition

S ⊆ ℤ² is N-avoiding if every triple q₁, q₂, q₃ ∈ S, repetitions allowed, satisfies |area(q₁q₂q₃) − N| > diam(q₁q₂q₃). f(N) is the largest |S|. With A₂ = |det(q₂ − q₁, q₃ − q₁)| (twice the area) and D₂ the largest squared side, the condition is |A₂ − 2N| > 2√D₂; both sides are ≥ 0, so it is equivalent to (A₂ − 2N)² > 4·D₂, which is what all three programs here evaluate, always in integers. The triple (p, p, q) gives |p − q| < N, so S has diameter less than N.

## Files

- `f352b.cpp`: the main program. `./f352b N --threads T` prints one line `N f x,y x,y ...` with the witness.
- `brute.cpp`: a direct brute force of the definition, with no symmetries.
- `check.py`: checks each line `N f points` in Python: distinct points, as many as f, and every triple with repetition.
- `run.sh`: runs `f352b` for N = START … END with THREADS threads; writes `results/N.txt` atomically (writes `.tmp`, passes it through `check.py`, renames it), `logs/N.log` with the timings, and the collected `table.txt` / `timing.txt`.
- `controls.sh`: controls that must fail, and searches that must succeed (below).

In the published folder the witnesses are in `../data/second/N.txt` and the logs in `../logs/second/`.

## Method of `f352b`

### Normalisation

Let S be N-avoiding with |S| ≥ 2. Translate it so that min x = min y = 0, and let W = max x, H = max y. Both coordinates have range < N because every pair is at distance < N, so W, H ≤ N − 1. If H > W, swap x and y (an isometry of ℤ²: it keeps areas and distances), so that 1 ≤ W and H ≤ W. Let

- L = (0, a) be the lowest point of the column x = 0,
- R = (W, c) be the highest point of the column x = W (a different column because W ≥ 1).

The half turn inside the box, (x, y) ↦ (W − x, H − y), keeps the box and changes (a, c) into (H − c, H − a), that is a + c into 2H − (a + c). If a + c > H, apply it. So every N-avoiding S has an isometric image that satisfies, for some (W, H, a, c) with 1 ≤ W ≤ N − 1, 0 ≤ H ≤ W, a + c ≤ H and W² + (c − a)² < N²:

1. S ⊆ [0, W] × [0, H];
2. L = (0, a) ∈ S and there is no point (0, y) with y < a;
3. R = (W, c) ∈ S and there is no point (W, y) with y > c;
4. S meets the row y = 0 and the row y = H.

The program goes through all such tuples and, for each, finds the largest S satisfying 1–4. The maximum over all of them is f(N) (the case |S| = 1 gives the initial value 1). This is exhaustive because conditions 1–4 follow from the normalisation without any further choice, and the search inside a tuple discards no set that satisfies them (below). The diameter pair and its lens, which the first program uses, are not used here.

### Search inside a tuple

Branch and bound by inclusion. State: F (points already included, initially {L, R}), P (candidates) and, for each w ∈ P, conf(w) ⊆ P.

- P is the set of cells of the box, minus those excluded by 2 and 3, such that F ∪ {w} is N-avoiding.
- u ∈ conf(w) if F ∪ {u, w} is not N-avoiding: |u − w| ≥ N or the triple (f, u, w) is forbidden for some f ∈ F. The relation is symmetric.
- Including v: P' = P ∖ (conf(v) ∪ {v}) and conf'(w) = (conf(w) ∪ {u : (v, w, u) forbidden}) ∩ P'. This keeps both invariants, so every F that is recorded is N-avoiding. An F is recorded only if it meets rows 0 and H.

Pruning (three rules, each valid for every set that satisfies 1–4 and contains F):

- **Class bound.** P is split greedily into classes of pairwise incompatible candidates (each new member is in conf of all earlier ones). A valid set takes at most one point per class, so |S| ≤ |F| + number of classes. Candidates are ordered by class and branched from the last: when the i-th is treated, the remaining ones are those of class ≤ class(i), and if |F| + class(i) ≤ the best known size, the branch is cut. After exploring the branch that includes a candidate, it is excluded.
- **Rows that must be met.** If F does not meet row 0 and no candidate is left in it, cut (the same for row H).
- **Support.** If F does not meet row 0, a candidate w outside that row can be in S only if some candidate of row 0 is compatible with it (not in conf(w)), because S contains a point of that row compatible with w. Candidates with no support are removed, repeatedly, until nothing changes; the same for row H.

The class bound is the same idea as greedy colouring in clique searches. What differs from the first program and from the site's method is the normalisation (the box and the extreme points of its side columns instead of the diameter pair and its lens), the split into tasks (W, H, a, c), the support filter and the code.

### Seeding phase

Before the exact search the program runs through the 300 groups (W, H, a) with W and H closest to 1.6·√N, with at most 2000 nodes per task, only to find a large witness early. Then the exact phase runs through all groups with no limit. Seeding raises the best known size only with sets that were found and checked, so it does not affect exactness.

### Representation and internal checks

Each row of the box is one 64-bit word, or two in boxes with W ≥ 64 (the program accepts N ≤ 128). The forbidden-triple test depends only on differences, so a table by differences is precomputed: for d = w − v and each vertical shift, the row of bits of the u with (v, w, u) forbidden. `--selftest` compares that table bit by bit with the predicate in random boxes, for one-word and two-word rows: 0 mismatches for N = 5, 30, 64, 65, 100 and 128. `--wide` forces two-word rows; it gives the same nodes and values as the one-word path for N = 12, 20, 26 and 33. At the end the program checks the witness again with every ordered triple with repetition, and `run.sh` also passes it through `check.py`.

`--checkpoint FILE` saves the best witness and the finished groups every 300 s (written to a `.tmp` and renamed). On resume, finished groups are skipped. This is sound because a finished group contains no set larger than the best one when it finished, and the best never decreases. Tested: an N = 45 run cut after 6 s and resumed gives the same result.

## Brute force `brute.cpp`

Every N-avoiding set has range < N in x and in y, so after translation it fits in the window [0, N − 1]². The brute force runs through all N-avoiding subsets of that window, without requiring them to meet the borders and without symmetries. It tests each new point with every ordered triple with repetition that contains it, and prunes only by size (|chosen| + |candidates| ≤ best). No code is shared with `f352b`.

## Controls (`controls.sh`, log in `../logs/second/controls.log`, 17 of 17 pass)

- `--above B` searches only for sets of size > B, with no initial witness. For N = 26, 40 and 47, B = f(N) − 1 finds a set of size 52, 82 and 98 that passes `check.py`, and B = f(N) answers `none_above`.
- `check.py` rejects a witness with a repeated point, one with a far point added, one with a point moved away and one a point short of its claimed size. It also rejects all 74 one-point extensions of the N = 40 witness inside its box enlarged by one (expected if f(40) = 82, but this does not prove it).
- `--selftest` reports 0 mismatches for N = 30, 65 and 100.
- The brute force agrees with `f352b` for N = 1 … 14 (`../logs/second/runs/brute_results.txt`; N = 15 did not finish in 590 s).

## Results

All values come from complete runs of `f352b`, on a shared machine (8 threads up to N = 64, 28 threads for N = 65 and 66), so the times are only indicative. Every witness passes `check.py`.

| N | f(N) | brute force | published | seconds |
|---|---|---|---|---|
| 1–7 | 1, 4, 4, 7, 9, 10, 12 | same | Kitamura (exact) | < 0.1 |
| 8–14 | 14, 16, 18, 21, 23, 24, 26 | same | EPAD report, same | < 0.1 |
| 15–26 | 28, 32, 32, 34, 38, 39, 41, 44, 45, 48, 52, 52 | — | EPAD report, same | ≤ 0.25 |
| 27–40 | 54, 56, 60, 61, 63, 65, 69, 69, 72, 74, 76, 78, 80, 82 | — | Kitamura's lower bounds: equal | 0.3–3.6 |
| 41–50 | 86, 88, 89, 93, 93, 97, 98, 100, 103, 104 | — | — | 4.1–32.6 |
| 51–59 | 108, 109, 112, 114, 116, 120, 121, 124, 126 | — | — | 47–510 |
| 60 | 128 | — | — | 681 |
| 61 | 129 | — | — | 2,071 |
| 62 | 132 | — | — | 2,053 |
| 63 | 134 | — | — | 4,085 |
| 64 | 137 | — | — | 4,908 |
| 65 | 139 | — | — | 1,947 (28 threads) |
| 66 | 141 | — | — | 2,679 (28 threads) |

Per-N times and node counts are in `../logs/second/runs/N.log`.

## Cost

Almost all the time goes into wide boxes (W between 0.6N and N), which are many and where the class bound is weak: their real maximum is around 35–45 points, but the bound comes out above f(N). Compact boxes, where the maxima are, are cheap. The time grows by about ×1.4 per step of N; two-word rows (W ≥ 64) cost about twice as much per node.

## Use

```
g++ -O2 -march=native -std=c++17 -o f352b f352b.cpp -lpthread
./f352b 40 --threads 8                  # one line "N f points"
./f352b 40 --threads 8 --above 81       # control
./f352b 100 --selftest
THREADS=28 START=60 END=66 ./run.sh     # resumes: skips existing results/N.txt and uses checkpoints/N.ck
bash controls.sh
```
