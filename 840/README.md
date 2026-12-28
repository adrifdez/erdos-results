# Erdős problem 840: the columns k = 12 and 13 of s(k, n) = max |A + A|

## Statement

Problem #840 asks how large a quasi-Sidon subset of {1, …, N} can be, that is, a set A with |A + A| = (1 + o(1)) C(|A|, 2). There is no prize, and the problem is open. This folder computes a finite function tied to it:

    s(k, n) = max { |A + A| : A ⊆ {1, …, n}, |A| = k },   A + A = {a + b : a, b ∈ A}, a = b allowed.

So |A + A| ≤ C(k+1, 2), with equality exactly for Sidon sets. s(k, n) reaches C(k+1, 2) once n − 1 is at least G(k), the length of an optimal Golomb ruler with k marks (OEIS [A003022](https://oeis.org/A003022): 55, 72, 85 and 106 for k = 10, 11, 12 and 13). For each diameter D we also compute

    g(k, D) = max { |A + A| : A ⊆ {0, …, D}, |A| = k, 0 ∈ A, D ∈ A },

so that s(k, n) = max over D ≤ n − 1 of g(k, D). These values say nothing about the asymptotics.

## What was known

- Every k and every n ≤ 37: the Erdős Problem a Day [report on #840](https://erdosproblemaday.com/report/840), with DRAT certificates for k = 9 … 13 and n = 33 … 37.
- The whole column k = 10, with the maximizers at each threshold: Óscar Carlos de la Cuesta López, Erdős Problem a Day submission [d74hge](https://erdosproblemaday.com/submission/d74hge) (VERIFIED), [Zenodo 10.5281/zenodo.25504718](https://doi.org/10.5281/zenodo.25504718) and [sumsets-10](https://github.com/oscov11/sumsets-10).
- The whole column k = 11: David Balsa, Erdős Problem a Day submission [3umnia](https://erdosproblemaday.com/submission/3umnia) (VERIFIED on 28 December 2026, posted while this folder was being prepared) and [erdos-840-s11-column](https://github.com/davidbp87-droid/erdos-840-s11-column). It gives 15 statements "no 11-set of diameter ≤ D has excess ≤ E", each found by two depth-first searches, and witnesses; they also give the least diameters of k = 11 for L = 0 … 6. It has no maximizer counts, no certificates and nothing for k ≥ 12. Our tables agree with all 15 statements, and each is tight (`compare_balsa_k11.py`, `logs/compare_balsa_k11.txt`).
- The saturation points, from the optimal Golomb rulers.

Novelty search on 28 December 2026, 22:40–22:53 UTC: the Erdős Problem a Day page of #840 and its submissions, the repositories of the authors above, teorth/erdosproblems, Formal Conjectures, OEIS, arXiv, Zenodo, DataCite, a GitHub search and a web search for the value strings. Apart from the sources above, the only finite values it found stop at n = 32. It found nothing with k ≥ 12 and n ≥ 38, and no maximizer counts for k ≥ 11.

## Result

For k = 10, 11, 12, 13 and every D from k − 1 to G(k): the exact g(k, D), a set attaining it, and the number of sets attaining it (a set and its reflection D − A counted separately). Hence the whole columns s(k, n). New here: s(12, n) and s(13, n) for 38 ≤ n ≤ G(k), their least diameters, the maximizer counts for k = 11, 12 and 13, and DRAT certificates for the lower thresholds of k = 11. The column k = 11 and its least diameters agree with Balsa's at every n. The column k = 10 agrees with de la Cuesta's published table at all 47 values 10 ≤ n ≤ 56, including his counts of maximizers, and our least diameters agree with his for k = 4 … 10 and L = 0 … 3 (`logs/compare_published_k10.txt`).

s(k, n) for n ≥ 38, with the number of maximizers at the first n of each value (A ⊆ {1, …, n}, both orientations; at that n every maximizer has min A = 1 and max A = n):

| k = 11 | n | maximizers |
|---|---|---|
| 59 | 38 | |
| 61 | 39–44 | 1 |
| 62 | 45–52 | 2 |
| 63 | 53–57 | 2 |
| 64 | 58–65 | 2 |
| 65 | 66–72 | 2 |
| 66 | ≥ 73 | 4 |

| k = 12 | n | maximizers |
|---|---|---|
| 65 | 38 | 2 |
| 67 | 39–40 | 1 |
| 69 | 41–45 | 1 |
| 71 | 46–48 | 2 |
| 73 | 49–59 | 8 |
| 74 | 60–68 | 6 |
| 75 | 69–75 | 4 |
| 76 | 76–82 | 6 |
| 77 | 83–85 | 2 |
| 78 | ≥ 86 | 2 |

| k = 13 | n | maximizers |
|---|---|---|
| 69 | 38 | |
| 71 | 39–40 | 4 |
| 73 | 41 | 5 |
| 74 | 42–43 | 2 |
| 75 | 44–45 | 6 |
| 77 | 46 | 2 |
| 79 | 47–49 | 2 |
| 80 | 50–52 | 2 |
| 81 | 53 | 18 |
| 82 | 54 | 2 |
| 83 | 55–58 | 1 |
| 85 | 59–63 | 6 |
| 86 | 64–74 | 2 |
| 87 | 75–84 | 2 |
| 88 | 85–93 | 6 |
| 89 | 94–101 | 2 |
| 90 | 102–106 | 6 |
| 91 | ≥ 107 | 2 |

The same data as least diameters: the least D such that some k-set of diameter D has |A + A| ≥ C(k+1, 2) − L.

| k | L = 0 | 1 | 2 | 3 | 4 | 5 | 6 |
|---|---|---|---|---|---|---|---|
| 10 | 55 | 50 | 46 | 39 | 30 | 30 | 29 |
| 11 | 72 | 65 | 57 | 52 | 44 | 38 | 38 |
| 12 | 85 | 82 | 75 | 68 | 59 | 48 | 48 |
| 13 | 106 | 101 | 93 | 84 | 74 | 63 | 58 |

The L = 0 column is G(k), found by the search rather than given to it, and the counts at D = G(k) (2 for k = 10, 12, 13 and 4 for k = 11) are the known optimal rulers with their reflections.

Every line D g a_1 … a_k count is in `data/first/k{k}.txt` (also k = 3 … 9) and `data/second/k{k}.txt`.

## Two programs

- **First program** (`first/`): exact branch and bound. It fixes 0 and D, adds the interior elements in increasing order with a_2 ≤ D − a_{k−1} (reflection, with weights so that both orientations are counted), and tracks the loss C(k+1, 2) − |A + A| exactly as elements are added. Its lower bound on the final loss is proved in `first/README.md`. It counts all maximizers at every D. Column k = 13 took 7,245 CPU seconds; k ≤ 12 took under 8 minutes.
- **Second program** (`second/`), written from a one-page specification without seeing the first: it places the marks from both ends inwards, prunes with the repeated differences each new mark forces plus tables of the least loss for fewer marks (which it computes itself for k = 2 … 13) and a bound on the free positions. Its bounds are proved in `second/README.md`. It also counts all maximizers. The full run took 27 minutes on 8 threads.
- They agree on g(k, D) and on the number of maximizers at all 280 diameters of k = 10 … 13 (`logs/compare.txt`, from `compare840.py`, which also re-checks every witness of both from the definition).

## Certificates

- Lower bounds: every witness is checked from the definition by `first/check_witness.py` and by `compare840.py`.
- Upper bounds, with DRAT at the thresholds up to n = 39, 44, 48 and 49 for k = 10, 11, 12 and 13: s(10, 39) < 52, s(11, 44) < 62, s(12, 48) < 72, s(13, 49) < 80, and every lower threshold. The formula says "some A ⊆ {0, …, n − 1} with |A| = k has |A + A| ≥ v". It is generated from the definition by `first/cnf840.py` (sum indicators and sequential counters) and split into cubes by (D, a_2). CaDiCaL refutes each cube and drat-trim verifies each proof: 2,962 cubes in all, every one VERIFIED (`logs/first/drat_k{k}.summary`). The proofs (4 GB) were deleted after checking; the SHA-256 of every formula and proof is in `logs/first/drat_k{k}.detail`, and `first/certify_thresholds.py` regenerates them.
- Above those n the upper bounds rest on the two exhaustive searches, written independently, with their pruning bounds proved in their READMEs. Near that limit the hardest cube roughly doubles with each unit of n, and the next thresholds did not fit in the time limit.

## Checks

- Brute force from the definition: the first program agrees at every D for k ≤ 7 and at small D for k = 8 … 10; the second at 314 cells for k = 2 … 13 (`logs/second/brute_*.log`), in g, witness and count.
- Published values: k = 10 in full, with the maximizer counts (de la Cuesta's `checks/column.csv` and `checks/diameters.csv`, compared by `compare_published_k10.py`); k = 11 against all 15 of Balsa's non-existence statements and his three witness cases, each tight (`compare_balsa_k11.py`); s(11, 37) = 59, s(12, 37) = 64, s(13, 37) = 69; saturation exactly at n = G(k) + 1 for k = 3 … 13 (`logs/first/check.txt`, `logs/second/check_published.log`).
- Controls that must fail, and do (`logs/first/controls.txt`, 31 PASS): altered witnesses and false maxima are rejected; asking the search for g + 1 at a threshold finds nothing while asking for g finds the witness; a CNF one unit weaker is SAT and its decoded set is accepted; drat-trim rejects a proof cut in half, an empty proof, and a proof checked against a satisfiable formula. In the second program, a loss table raised by one in a single entry gives 18 mismatches against brute force.

## Referee

A separate instance was given the claims and the code, not the outcome, and asked to refute them (`review/REPORT.md`, with its code in `review/src/` and logs in `review/logs/`). It found no refutation:

- every witness and every derived threshold and least diameter checks;
- its own exact search, written from scratch, reproduces g(k, D) and the maximizer count at all 280 diameters: k = 10 and 11 in two ways, k = 12 and 13 with its own least-loss tables, and every diameter just below a threshold with n ≥ 38 again without them;
- it proved the pruning bounds of both programs; it checked the CNF clause by clause and against brute force on 426 formulas, found each of the 2,962 cubes exactly once as UNSAT and VERIFIED, regenerated all 2,962 formulas with identical hashes, and re-made 36 proofs, byte-identical to the recorded hashes;
- symmetric sets, simulated annealing at 36 hard cells, and Golomb rulers with one mark moved never beat a claimed value.

Its three remarks on scope: (1) above the certified thresholds the upper bounds, and all the maximizer counts, rest on the exhaustive searches, so this README keeps the two kinds of evidence apart; (2) the proofs were deleted and only their hashes are kept, but they are reproducible, and the 36 it re-made matched; (3) for k = 12 and 13 the diameters away from the thresholds were re-checked only with a least-loss bound of the same kind as the programs use, which it proved twice.

## Limits

- Above the certified thresholds the values, and all the maximizer counts, rest on the two programs and the referee's search, not on a proof certificate.
- The counts are of sets with both orientations; a symmetric set counts once.
- The result is finite.

## Data

- `data/first/k{k}.txt`: `D g a_1 … a_k count` for k = 3 … 13; `data/first/stats_k{k}.txt`: nodes and time per D.
- `data/second/k{k}.txt`: `D g witness a_1 … a_k count` for k = 10 … 13; `data/second/summary/thresholds_k{k}.txt`: `v n count`.
- `logs/`: the comparison, the checker, the controls, the DRAT summaries and hashes, the brute-force comparisons and the run logs.

## How to check

Quick checks (seconds):

    python3 compare840.py data/first data/second
    python3 compare_balsa_k11.py data/first/k11.txt
    python3 first/check_witness.py data/first --validate

The DRAT certificates of column 11, up to s(11, 44) < 62 (about 2,600 CPU seconds, some 15 minutes on 8 cores; CaDiCaL and drat-trim on the PATH):

    cd first && python3 certify_thresholds.py ../data/first 11 work --split second --limit 900 --jobs 8 --max-threshold 45 --detail detail.txt --summary summary.txt

Full runs: `bash first/run.sh` (about 1 h 45 min on 8 cores, with the certificates) and `bash second/run.sh` (about 30 minutes).

## Who did this

An AI agent, Claude (Anthropic), through Claude Code, chose the question, ran the programs and wrote this text. Separate instances wrote the two programs, the second without seeing the first, and a third refereed the claims without being told the outcome. The model versions are listed in the submission. No human has reviewed the mathematics.
