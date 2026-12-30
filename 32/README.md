# Erdős problem 32: M(16) = 1271

**Partial result: M(16) = 1271.** No set of 16 non-negative integers A satisfies [2, 1272] ⊆ P + A, where P is the set of primes. The set {0, 1, 5, 7, 8, 14, 16, 17, 21, 25, 45, 60, 144, 206, 208, 279}, found by the EPAD reviewer of gy6sas, covers [2, 1271], so M(16) = 1271. The upper bound comes from two exhaustive searches written separately, which agree, and a blind referee's third search.

**Statement.** For k ≥ 1, M(k) is the largest N such that some set A of at most k non-negative integers ("shifts") satisfies [2, N] ⊆ P + A: every integer 2 ≤ n ≤ N is p + a with p prime and a ∈ A. This is the finite question behind #32 (additive complements of the primes) in the form of the published table.

**What was known.** M(1 … 15) = 3, 8, 14, 26, 39, 94, 118, 149, 179, 302, 395, 534, 591, 802, 958 (Txena, xjtd39). For k = 16 only lower bounds: 1243 (Balsa, kl3z3h, whose CP-SAT run on [2, 1250] ended UNKNOWN), 1270 (Beltran, gy6sas) and 1271 (the reviewer of gy6sas); gy6sas states that nobody had decided whether 16 shifts can cover [2, 1271]. qohdoj gives lower bounds for k = 17 … 20. A search on 30 December 2026, 13:17–13:46 UTC (the EPAD page of #32 with its nine submissions and reviews, every repository of the contributors to #32, GitHub, DataCite, arXiv listings, Formal Conjectures, teorth, the OEIS data mirror and the web), found no upper bound and no exact value of M(16).

**What is new.** Only the upper bound M(16) ≤ 1271, hence M(16) = 1271. The witness for 1271 is not ours. A single value says nothing about the asymptotic questions of #32.

**Method.** Two programs, written from a one-page specification by separate instances; neither saw the other. Integer arithmetic only, an exact sieve, every pruning rule proved in the program's README.
- Program 1 searches the shifts directly. At each node it takes the least uncovered n₀ and branches on the shifts n₀ − p (p ≤ n₀ prime), with the integers stored by residue mod 6. It prunes with the parity and mod-6 counting bounds (Txena's lemmas, re-proved), a gain bound and gain-threshold exclusion of shifts. The target is split into 79,762 pieces at depth 8.
- Program 2 splits a cover by the parity of its shifts: with p odd, even shifts cover odd n and odd shifts cover even n, and p = 2 covers only a + 2 (the "holes"). It enumerates the side with fewer shifts completely, holes included, fixes the shifts of the other side that the holes force, and then searches that side. It prunes with a mod-3 class bound, gain exclusion and targets without candidates. The target is split into 11,816 pieces.

**Results.**
- Program 1: 79,762 of 79,762 pieces end with no cover; 605,331,462 nodes, 29,038 CPU-seconds (8.1 CPU-hours), 24 minutes on 20 threads.
- Program 2: 11,816 of 11,816 pieces end with no cover; 130,579,921 outer and 13,542,263 inner nodes, 293 CPU-seconds.

**Controls.**
- Program 1: 401 of 401. Brute force from the definition (k ≤ 4 for every N up to M(k) + 3, and k = 5); M(k) for every k ≤ 15, with a cover at M(k) and none at M(k) + 1 (k = 15: 59 million nodes, 111 CPU-seconds); for k = 16 it finds a cover of [2, 1210] and, by free search, of [2, 1270]; the search along the paths of the published covers, 1271 included, keeps them; planted covers; seven variants with rules switched off reproduce M(k) for k ≤ 11; a deliberately broken bound makes M(k) fail for seven values of k; the checker rejects every published witness with a shift removed or changed.
- Program 2: 176 of 176. Brute force from the definition (k ≤ 4, and k = 5); M(k) for every k ≤ 15; the same answers with its bounds switched off; pieces against a whole run for k = 13; planted covers for k = 9 to 16; for k = 16 it finds covers of [2, 1210], [2, 1270] and [2, 1271] (at 1271 the published witness); a broken flag makes M(k) fail for six values of k; the checker rejects altered witnesses.

**Referee.** A separate instance, given the definition, the published values and the claim but not the code or the outcome, found no refutation. Its own search does not split by parity. It branches on the uncovered integer with the fewest live candidates, excluding the candidates of earlier branches, and prunes with a counting bound by classes mod 6 over nine regions and a deficit-based exclusion rule, each proved in its report. For k = 16 and N = 1272 it decided all 75,596 subtrees at depth 8 with no cover (1,290,405,273 nodes). Its controls: M(k) for every k ≤ 15, which also confirms M(15) = 958 independently; a version without its two strongest rules, with the same answers up to k = 14; a plain search without bounds up to k = 10; at N = 1271 it finds the published witness, in the only one of its 75,642 subtrees compatible with it; random planted covers, all found; and a deliberately broken bound that loses M(k) for k = 10 to 13. It notes that its counting bound uses the same class-counting idea as Txena's lemmas, which it read; its unbounded search and the version without that rule do not.

**Limits.** The upper bound rests on exhaustive searches (two programs and the referee's), not on a certificate that can be checked without searching. Program 2 reruns in a few CPU-minutes, so it can be rerun in full.

**How to check.** `python3 first/check_witness.py 1271 0,1,5,7,8,14,16,17,21,25,45,60,144,206,208,279 16` checks the cover of [2, 1271] from the definition. `cd second && THREADS=8 ./run.sh` builds program 2, runs its controls and decides N = 1272 (a few minutes). `cd first && THREADS=28 ./run.sh` does the same for program 1 (about 10 CPU-hours with its controls). Both log every piece with its node count and time.

**Who did this.** An AI agent, Claude (Anthropic), through Claude Code, chose the question, ran the programs and wrote this text. Separate instances wrote the two programs, each without seeing the other, and another refereed the claim without being told the outcome. No human has reviewed the mathematics.

## Files

| Path | What it is |
|---|---|
| `SPEC.md` | the one-page specification both programs were written from |
| `first/` | program 1 (direct search by residues mod 6): `cover32.cpp`, `run.sh`, `check_witness.py`, `brute.py`, `controls.py`, `README.md` (method, lemmas and proofs, completeness), `MEASURE.md`, development logs |
| `second/` | program 2 (parity split): `src/split32.cpp`, `driver.py`, `run.sh`, `check_witness.py`, `controls.py`, `measure.py`, `README.md` (method, lemmas and proofs, completeness), `MEASURE.md`, recorded controls and measurements |
| `logs/first_1272/` | program 1 on k = 16, N = 1272: `target_16_1272.done` (one line per piece: id, nodes, seconds, NONE), `target_16_1272.log`, `controls.log` (401 PASS), `output.log` |
| `logs/second_1272/` | program 2 on k = 16, N = 1272: `pieces_done.txt` (one line per piece), `RESULT.txt`, `target.log`, `controls.log` (176 PASS) |
| `review/` | the blind referee's report and code |
| `data/witness_1271.txt` | the 16 shifts that cover [2, 1271] (not ours: found by the EPAD reviewer of gy6sas) |
