# Referee report, round 2: f(49) = f(50) = f(51) = 22

**Outcome.** I could not refute the claim. Each program, on its own logs, proves K(48,s) ≥ 22−s for every s, and the three witnesses are correct. No s fails. The one point to watch is s = 9 of `descending`: `s9.log` alone gives only 12, and the needed 13 comes from `s9_resumed.log`. I reproduced that step. The defects of `check.py` from round 1 are fixed. `controls.sh` has a new defect, described below, that does not touch the claim.

## 1. New mode of descending.cpp

Read line by line against the round 1 version.

- **Only proved bounds.** `boundsProvedIn` reads only lines that start with `UNSAT s=<s>`. Such a line at (N,k) proves K(N,s) ≥ k+1. The running maximum over N is valid because K does not decrease with N. A missing log or a line cut short gives weaker bounds, never stronger ones.
- **Only lengths below N.** `need` may now hold nonzero values at N and above, which never happened before. They are not used: `survives` and `outstanding_` test `length < vertices`, and `need_[first]` requires 2·first < next ≤ 2N, so first < N.
- **The decision.** With six arguments it decides budget = limit − s. For `9 42 21 28 s9.log` that is k = 12, and UNSAT gives K(42,9) ≥ 13 = 22 − 9.
- **It trusts the log.** It does not check that the log has no gaps. I checked that separately (section 2).
- **Normal mode unchanged.** The refactor only moves the timing and printing. New binary, s = 2..6 and 14..20, limit 21: every UNSAT and EXCEEDS line has the same N, k and node count as the supplied logs. s = 7..13 was not run in normal mode.
- Three UNSAT steps run with the whole log, which includes steps for lengths ≥ N, gave the same node counts as logged.

## 2. The logs, each program on its own

N = 48, needed: K(48,s) ≥ 22−s. For s ≥ 22 it is trivial, for s = 21 it holds because K ≥ 1 when s < N, and K(48,1) = 93. For s = 2..20, `chain.py` follows each log and requires: start at N = s+1 and k = 0; after UNSAT the same N with k+1; after SAT the next N with the same k; every bound for a shorter length already settled in the same file.

First N at which each program proves 22−s (the same N for both programs in every case):

| s | 2 | 3 | 4 | 5 | 6 | 7 | 8 | 9 | 10 | 11 | 12 | 13 | 14 | 15 | 16 | 17 | 18 | 19 | 20 |
|---|---|---|---|---|---|---|---|---|---|---|---|---|---|---|---|---|---|---|---|
| 22−s | 20 | 19 | 18 | 17 | 16 | 15 | 14 | 13 | 12 | 11 | 10 | 9 | 8 | 7 | 6 | 5 | 4 | 3 | 2 |
| N | 22 | 22 | 29 | 30 | 35 | 36 | 41 | 42 | 45 | 44 | 47 | 47 | 48 | 48 | 47 | 44 | 41 | 39 | 41 |

- Gaps, unreadable lines, wrong starts, unproved bounds: none.
- **`windows`:** all s pass. The logs that stop early (s = 7..17) already contain the UNSAT step that is needed.
- **`descending`:** all s pass. For s = 9, `s9.log` ends at N = 40, k = 12. The resumed step at N = 42 uses only the UNSAT lines of that same log. N = 41 has no line of its own, and K(41,9) ≥ K(40,9) ≥ 12 is enough.
- **SAT sets:** 716 (`windows`, s = 2..21) and 519 (`descending`) checked with my own routine: size at most k, sums in range, α ≤ s. None fails. None contradicts a proved window bound, and neither do the witnesses.
- Where both programs give an exact K(N,s) they agree.

The bound for N = 48 carries over to N = 49 and 50 by monotonicity, so f(49), f(50), f(51) ≥ 22. The witnesses for n = 49, 50, 51 have |B| = 10, 9, 8 and max|C| = 12, 13, 14, total 22 each.

## 3. Reruns

- **Resumed step s = 9, N = 42, k = 12**, new binary, 28 threads: UNSAT, 1,973,542,054 nodes, 180 s. Same node count as the log.
- **Every UNSAT step that the bound needs** (s = 2..20, k ≤ 21−s), one at a time, with bounds taken only from the earlier lines of the same program's log: 209 for `windows` and 208 for `descending`, plus the resumed step. All UNSAT, all with exactly the logged node count, including the longest (s = 11, N = 44, k = 10).
- `windows` steps were run by a small driver around the unchanged search code. `descending` steps used the new mode.
- These reruns show that the logs are genuine and complete. They use the same code, so the independent evidence is the agreement of the two programs and the round 1 tests.

## 4. check.py and controls.sh

`check.py`, compared with the version of round 1; the CNF encoding is unchanged.

- Defect 1 (unchecked steps reported as proved): fixed. There is no step list, a bound is stored only after VERIFIED, and the first failure stops the chain. My round 1 example now exits 1.
- Defect 3 (no target, empty folder accepted): fixed. It takes a goal K(N,s) ≥ m and accepts only if a verified step with length ≤ N reaches it.
- Defect 4 (two files with the same k): fixed, now an error.
- New ways to accept a false step: none found. Tried: a goal too high, a goal at a shorter N than proved, a false premise, a false step, twin files, a chain without k = 0, a missing folder, the old call syntax, a missing proof checker. All exit 1. A true chain with a true goal exits 0.
- `verify.py` now compares `largest_C`, and all 22 witnesses pass.

`controls.sh`, by reading, plus one run with a folder that does not exist: the six damaged inputs are well chosen and should each be rejected for the intended reason. The seventh, `higher_goal`, asks for K(40,17) ≥ 3, which is true (the logs give 4), so it only tests that a chain that stops short is refused. That depends on `.sets` files I do not have. See defect 1 below.

## Defects by severity

1. **Medium, `controls.sh`: it passes when nothing works.** Any nonzero exit counts as a rejection: a crash, a missing tool, a missing folder or the 100 s timeout. There is no positive control. Input: `controls.sh /nonexistent /nonexistent` prints "rejected" for all seven controls and exits 0. Fix: first require that the undamaged s = 12 chain with goal `40 7` is accepted, and check the reason for each rejection.
2. **Low, dossier: the `descending` proof for s = 9 is split over two files**, and the program does not check that the log it resumes from has no gaps. Say so wherever the logs are cited.
3. **Low, new mode of `descending.cpp`: N is not checked.** With N = 1 it would read outside an array. Found by reading, not run. No run in the claim is affected.
4. **Still open from round 1, low:** N is silently capped at 62. Irrelevant for N ≤ 50.

## Not checked

- Certificates: the round 2 folder has no `.sets` files, and I had no `drat-trim`. The `check.py` tests used my own small RUP checker, on chains with s = 3 and N ≤ 9.
- `controls.sh` with real data.
- K(48,s) by a third method: my own searches do not reach that size.
- Novelty and the contents of A401830.

## Files

`chain.py`, `replay_windows.cpp`, `replay.sh`, `after_round2.sh`; outputs in `logs/round2/`.
