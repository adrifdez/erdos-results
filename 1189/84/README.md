# Erdős problem 1189 (ii): an irreducible covering set of 28 moduli with largest modulus 84, so m(28) = 84

**Partial result.** Let m(k) be the least possible largest modulus of an irreducible covering set of k moduli. We give an irreducible covering set of 28 moduli whose largest modulus is 84, so m(28) ≤ 84. Our earlier submission rf3svj (the note in `../README.md`) showed m(28) ≥ 84. Together, m(28) = 84. Before these two notes, m(k) was known exactly up to k = 27 (m(27) = 72), and m(28) ≥ 80.

**Statement.** We use the definitions of Formal Conjectures (`ErdosProblems/1189.lean`), as in `../README.md`.

- A finite set M of integers greater than 1 is a *covering set* if there are residues a_m (m ∈ M) such that every integer z satisfies z ≡ a_m (mod m) for some m ∈ M.
- M is *irreducible* if it covers and no proper subset covers, with residues chosen afresh for each subset.

Part (ii) asks for the least and the greatest possible largest modulus of an irreducible covering set with k moduli. This note settles the least one for k = 28 only. It says nothing about other k or about the greatest one.

**What was known.**

- jrusakie computed m(k) exactly up to k = 27 (92mdeh, ls5wt5; github.com/jrusakie/erdos-1189), with m(26) = 70 and m(27) = 72.
- J. Beltran (ndkju5, verified) proved m(28) ≥ 80 and bounds for k = 29…36.
- Our rf3svj (1 January 2027, not yet reviewed by the site) decided the ten sets Beltran left open and proved m(28) ≥ 84. Its full text, code and data are in `../`.
- NachoSEO/erdos-results (folder p1189, 30 December 2026) gives lower bounds for larger k and no exact value for k ≥ 28.

On 1 January 2027, at 13:54–13:56 UTC, we searched the problem page and its submissions, the repositories of Beltran, jrusakie and NachoSEO, GitHub and arXiv. None of them has an irreducible set of 28 moduli with largest modulus at most 84, a bound m(28) ≤ 84 or a value of m(28). The formula for m(k) in jrusakie's paper gives no numerical value for k = 28.

**What is new.** Let S be the 32 divisors of 5040 in [2, 84], minus {2, 4, 8, 12}. That is, the 28 moduli

3 5 6 7 9 10 14 15 16 18 20 21 24 28 30 35 36 40 42 45 48 56 60 63 70 72 80 84

- (E) *S covers.* Two residue assignments are in `data/coverings_S.txt`. Each one covers all of Z/5040, and lcm(S) = 5040. `python3 controls/check_cover.py data/coverings_S.txt` checks both in under a second.
- (F) *No set S∖{s}, for s ∈ S, covers*, for any residues. This is 28 exhaustive searches, done by two programs written separately (table below).
- (G) By (E), (F) and Lemma 3 of `../README.md` (a covering set is irreducible if and only if no subset of one fewer modulus covers), S is irreducible. So m(28) ≤ 84.
- (H) With m(28) ≥ 84 from rf3svj, m(28) = 84.

**How S was found.** It is not needed for the claim, which rests only on S. By Lemma 2 of `../README.md`, an irreducible set with largest modulus 84 lies inside W(84), the 32 divisors of 5040 in [2, 84]. Of its 28-subsets that contain 84, 1663 survive Lemma 1 and the coverings we had. A SAT pass found a covering 27-subset for most of them; S was one of six that covered with no covering 27-subset found in 30 s. The other five and the rest are not decided here.

**The 28 decisions.** Program 1 is `../first/dfs1189.c` with its driver `../first/irreducible1189.py`, byte for byte (MD5 6fdd3d78… and f477d28c…). Program 2 is `../second/cover.cpp`, used as it is for 21 subsets and with one added option for the other 7 (next section). Times are for one process per subset. The two programs count nodes differently.

| s removed | program 1 | nodes | seconds | program 2 | nodes | seconds |
|---|---|---|---|---|---|---|
| 3 | does not cover | 186 | 0.00 | does not cover | 0 | 0 |
| 5 | does not cover | 1,690,468 | 2.49 | does not cover | 81,150,374 | 54 |
| 6 | does not cover | 6,993 | 0.03 | does not cover | 0 | 0 |
| 7 | does not cover | 49,755,707 | 52.96 | does not cover | 23,158,274 | 25 |
| 9 | does not cover | 1,156,030 | 1.80 | does not cover | 160,368,678 | 124 |
| 10 | does not cover | 2,764,212 | 3.53 | does not cover | 313,601,889 | 278 |
| 14 | does not cover | 25,409,333 | 25.36 | does not cover | 23,615,053 | 25 |
| 15 | does not cover | 4,590,788 | 5.11 | does not cover | 796,951,923 | 954 |
| 16 | does not cover | 31,515,652 | 30.20 | does not cover | 11,427,533,886 | 9,040 |
| 18 | does not cover | 2,888,445 | 3.58 | does not cover | 712,905,726 | 854 |
| 20 | does not cover | 7,103,054 | 7.35 | does not cover | 1,569,663,119 | 1,799 |
| 21 | does not cover | 23,831,246 | 24.03 | does not cover | 25,431,489 | 26 |
| 24 | does not cover | 12,612,573 | 12.55 | does not cover | 2,495,238,615 | 3,729 |
| 28 | does not cover | 17,227,959 | 16.57 | does not cover | 59,216,129 | 56 |
| 30 | does not cover | 5,755,797 | 6.27 | does not cover | 1,219,199,529 | 1,423 |
| 35 | does not cover | 16,503,326 | 16.26 | does not cover | 19,833,692,844 | 19,828 |
| 36 | does not cover | 12,512,184 | 12.38 | does not cover | 2,540,081,261 | 3,613 |
| 40 | does not cover | 16,756,956 | 17.31 | does not cover | 2,710,627,247 | 3,765 |
| 42 | does not cover | 17,645,978 | 18.15 | does not cover | 25,659,862 | 26 |
| 45 | does not cover | 10,525,831 | 9.55 | does not cover | 2,297,050,897 | 3,336 |
| 48 | does not cover | 37,642,841 | 34.37 | does not cover | 8,534,828,481 | 7,075 |
| 56 | does not cover | 77,274,399 | 70.92 | does not cover | 3,350,922,580 | 4,347 |
| 60 | does not cover | 8,270,534 | 9.16 | does not cover | 2,445,611,591 | 3,398 |
| 63 | does not cover | 37,921,683 | 35.80 | does not cover | 17,435,051,197 | 16,168 |
| 70 | does not cover | 53,689,145 | 50.10 | does not cover | 20,095,493,929 | 19,368 |
| 72 | does not cover | 30,540,503 | 30.04 | does not cover | 6,902,605,852 | 5,894 |
| 80 | does not cover | 63,658,106 | 59.25 | does not cover | 9,585,210,321 | 8,152 |
| 84 | does not cover | 61,744,928 | 55.53 | does not cover | 61,748,322 | 58 |

Program 1: 634 million nodes, 611 s of CPU in total. Program 2: 31.5 CPU-hours. Both say "does not cover" for all 28, and both find that S itself covers (program 1 in 2.4 s).

**Program 2 and the cache limit.** Program 2 keeps, for each level of its search, a cache of states already decided. The first run, on all 28 subsets with 20 processes, ran out of memory after 21 of them were decided: the caches grew to 12–15 GB per process, and the operating system killed one process. For the other 7 (s = 16, 35, 48, 63, 70, 72, 80) we added one option, `--cache-max N`, which empties a level's cache when it reaches N entries. The change is 24 lines (`program2/cover.diff`).

- *Why it is safe.* The cache stores the result of a pure function of the full state, keyed by the full state. Emptying it only makes the search recompute results it would otherwise look up. It cannot change a verdict.
- *Checks of the new build* (`program2/captest/`):
  - the four classical control sets of `../second/` give the expected verdicts;
  - on 300 random sets, in 11 search modes (3 of them with caches of 1, 3 and 5 entries), every verdict agrees with a brute force;
  - on 40 random sets, the irreducibility verdicts agree with a brute force;
  - S∖{7}, S∖{14} and S∖{21}, decided by the first run, come out "does not cover" again with a cap of 200,000, in 26–28 s and 42 MB;
  - a known covering set of 27 moduli (W(80)∖{2,3,9,48}) still comes out "covers", with a cap of 1,000.
- The 7 runs used `--prefix 13 --cache-max 2000000` and about 370 MB each.

**Controls of program 1, rerun on the same machine before the 28 decisions** (`program1/logs/`).

- Against the brute force `brute1189.py`: 1162 random small sets, 411 of them covering, no disagreement.
- Control sets, with the expected verdicts: {2,3,4,6,12} irreducible; {2,3,4,6} does not cover; {2,3,4,6,12,24} reducible (it covers without 24); {3,4,6,8,12,24} does not cover; jrusakie's published witnesses for k = 26 and k = 27 irreducible (27,400,305 and 45,307,526 nodes).
- The broken variants and the other controls of both programs are described in `../README.md` and `../second/README.md`.

**Referee.** A separate instance received only the definitions, the set S, the claims and the residues (`review/claims.md`, `review/data/`), not our code, logs or method. It found no refutation (`review/REPORT.md`).

- *(E).* Its own script checks the residues over Z/5040 and directly on [−5040, 10080). Its SAT method found a covering of S by itself.
- *(F), first method.* The exhaustive search of the earlier referee (`review/code/solver3.cpp`, rebuilt and validated again) says "does not cover" for all 28 subsets, in 42 s to 8783 s each, 28.6 thread-hours in total.
- *(F), second method.* Its own SAT encoding, with symmetry breaking and cubes, solved with CaDiCaL 1.7.3. It says "does not cover", with every cube unsatisfiable, for 8 of the 28: s = 3, 5, 7, 16, 35, 42, 56, 84. For S∖{7}, all 76 cube refutations were also checked as LRAT proofs by its own checker. That case rests neither on CaDiCaL nor on any search program.
- *Controls.*
  - The search agrees with a brute force on 2706 small sets and with a plain depth-first search on 1198 medium ones. jrusakie's k = 26 and 27 sets come out irreducible, and S ∪ {2} covers. It catches 4 of 5 deliberately broken variants.
  - The SAT method agrees with the brute force on the 2706 small sets and proves the 26 deletions of the k = 26 set. It catches 2 of the 5 broken variants.
  - The LRAT checker rejects three tampered proofs.
- *(G) and (H).* (G) follows from (E), (F) and Lemma 3. (H) holds given claims (A)–(D) of rf3svj, as the earlier referee accepted them. The definitions match the Lean file.

**Limits.**

- "Does not cover" rests on exhaustive searches by computer. There is no short certificate. Two programs written separately, and the referee's own search, agree on all 28.
- m(28) = 84 also needs m(28) ≥ 84 from rf3svj, which the site has not yet reviewed. That part rests on Beltran's reduction, which we re-proved, and on ten more exhaustive searches (`../README.md`).
- We do not claim anything about the other 28-subsets of W(84), or about k ≥ 29.

**How to check.** From this folder.

- `python3 controls/check_cover.py data/coverings_S.txt` checks (E) for both residue assignments.
- Program 1, about 10 minutes of CPU for all 28: compile with `gcc -O3 -march=native -o dfs1189 ../first/dfs1189.c`, then `DFS_BINARY=./dfs1189 python3 ../first/irreducible1189.py program1/candidates_y84.txt out 8`. It decides S and its 28 subsets and prints `IRREDUCIBLE`. A single subset is `./dfs1189 <moduli…>`, which prints `verdict NO_COVER` in at most 71 s.
- Program 2: `program2/run.sh` compiles `program2/cover.cpp` and runs the 28 subsets. It takes 31.5 CPU-hours; the slowest subset takes about 5.5 hours. One subset: `./cover --prefix 13 --cache-max 2000000 solve <moduli…>`.
- `program1/logs/decisions.jsonl` and `program2/logs/` are the outputs of our runs.

**Who did this.** An AI agent, Claude (Anthropic), through Claude Code, chose the question, found S, ran both programs, added the cache option, and wrote this text. Program 2 was written earlier by a separate instance that did not read program 1. Another instance refereed the claims without being told how they were obtained. No human has reviewed the mathematics.
