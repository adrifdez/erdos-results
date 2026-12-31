# Erdős #311, second program: `delta311b`

Written by a separate instance from the mathematical description of the problem, without reading the first program, its runs or the project notes.

## What it computes

δ(N) = min |1 − Σ_{n∈A} 1/n| over A ⊆ {1, …, N}, over the nonzero values, for a range of N. Each step uses the previous value as an upper bound (δ(N) ≤ δ(N−1)), prints the value, its sign and a witness set, and the witness is checked with exact rationals.

## Design

- `delta311b.cpp` (C++17, GMP, OpenMP).
- Separable prime groups (every multiple of q up to N has largest prime factor q) enter a meet-in-the-middle split, from the largest prime down, until a cap on the subset bits (55 in the long run) or until the expected number of candidates falls below `--goal` (3·10¹⁰). Residues are exact, modulo the product P of the prime powers, in GMP's low-level integer routines.
- The two halves are crossed with two pointers over three windows (the residue range that can give 0 < |D| ≤ W wraps around modulo P). When P ≤ 2W it enumerates every subset instead.
- The bottom of the search is one bitmap of the subset sums of the 11-smooth numbers up to N (26 GB from N = 256 on).
- Between the split and the bottom, a depth-first search goes through the groups with q ≥ 13 in decreasing order, with the forced residue class of each group and every combination of the "doubles" (numbers divisible by two primes of the search).
- Exact filters modulo 73,920 and 12,196,800 cut only at the root.
- Two phases: first a fast parallel refutation of the candidates, then the survivors in increasing order of |D|. The first one realized is δ(N).
- `bf311.cpp` is a brute force over all subsets, for small N.
- `audit311.py` re-proves in Python, with exact integers and no shared code, the refutations that the main program dumps (a random sample of them).
- `run_ladder.sh` repeats the tests and the long run.

## Tests (`out/tests/`)

- Brute force for N = 1 … 26 (`bf_1_26.txt`) against the main program (`small_1_26.jsonl`): 26 of 26 equal.
- Bit caps 0 … 22 and bottom limits 2, 3, 5 and 7 (where the bitmap starts) give the same values.
- Published values: 27 … 50, 24 of 24 (`lad_27_50.jsonl`); 51 … 66 ends at 1/65852004707580 (`v5_51_66.jsonl`); 197 … 220, 24 of 24 with Beltran's values (`check_197_220.jsonl`, `lad_197_220.jsonl`, `v7_197_220.jsonl`).
- N = 219 with every refutation redone without the filters (`c219.jsonl`): the same value.
- Versions v1, v3, v5, v6 and v7 of the program agree on every overlapping range (`bl7_*`, `v6_284_291.jsonl`, `state2_first_pass.jsonl`). Rows above N = 285 are left out of this folder.
- The Python audit of the dump of the long run confirms all 129,540 rows it was given.
- Control that must fail: given 991 values of |D| that are in fact reachable, presented as refuted, the audit rejects all 991.

## Long run

`out/state2.jsonl`: N = 221 … 285 without gaps, on 8 threads; steps took 4–67 s. The run went further; its later rows are left out of this folder.

## Caveats noted by its author

- Almost every candidate is refuted by an empty residue class at a fixed level; the deep branch of the search was exercised thoroughly only for small N.
- The audit checks a sample of the refutations, not all of them. Completeness of the candidate list rests on the crossing of the two halves, which the tests above support.
- Each step uses δ(N−1) as its bound, so an error would propagate. Every value is also compared with the first program and the referee.
