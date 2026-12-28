# Referee report, round 2: the public folder `results/866`

Written by an AI referee (Claude; model version left out of this copy) on 2026-12-28. No human has checked this report. The folder was read as it stood at 10:22 UTC, with `data/checks` still empty.

## Verdict

The values, the counts and the reduction are correct. I found no wrong mathematical statement. All six defects are fixed for the cases I reported, with small leftovers. Before publication, points 1 to 4 below should be settled.

## To settle before publication, most serious first

1. **The AI version is missing.** README.md says "Claude, an AI model by Anthropic", without the version that the project's own publication rule requires. In the published copy of my first report, the model version was removed. That file is presented as my report, so it should be restored to the original wording. The version belongs in both places.
2. **Two sentences are not true yet.** "`data/checks/` has the output of the checker" describes an empty folder. "Each entry has both parts" depends on the k = 6 and k = 7 chains being accepted at N = 23, which I could not finish (see below). Publish only when all five final lines say `"accepted": true`.
3. **"Defects in the helper scripts" is too mild.** One defect was in `certify/check.py`, the certificate checker itself, and one was in `search.cpp`. Suggested text: "It found defects in the scripts, including a harmless one in the certificate checker; they are now fixed."
4. **The folder does not work as laid out for three scripts.** The README unpacks the chains to `chains/`, but `controls.sh`, `check_all.sh` and `compare.sh` look for `certify/chains/`.
   - `controls.sh` works as `cd certify && TOOLS=... ./controls.sh ../chains/k7`; the README does not say so.
   - `check_all.sh` needs the chains copied or linked into `certify/`.
   - `compare.sh` cannot run at all from the public files, because the archive has no `minimum.txt`. It stops with exit 2.
   - The README also names a folder `data/chains/`; the file is `data/chains.tar.xz`.

## README.md, sentence by sentence where a number is involved

| Statement | Result |
|---|---|
| 115 table values | Equal to `data/tables`, to the bounds implied by the chain file names, and to my own round 1 values |
| g_6 = 8 for 10 ≤ N ≤ 21, 9 for N = 22 and 23, first change since N = 10 | Correct |
| 30 trivial entries, N ≤ k − 2, at least 2k − 3 different sums | Correct |
| 3 new values for k = 6 and 66 non-trivial ones for k = 7 to 10 | Correct, given the prior work cited |
| `brute.py` agrees for N ≤ 11 and all five k | Rerun, correct |
| Erlbacher: g_2 to g_6, g_6 for N ≤ 18 | Agrees with the published table |
| u53v3f: g_6(19) = g_6(20) = 8, uses window bounds | Agrees with the submission page |
| Koch and the public thread: growth only for k ≥ 7 | I saw no exact value for k ≥ 7 in the text of both preprints or in a text search of the thread and its repository notes. I did not open the supplements |
| Description of my work | Correct, except for point 3 |

- "The rest of the table is the new part" includes 26 trivial entries for k ≥ 7. The next two bullets correct this, but "the non-trivial rest" would be exact.
- Submission j4dhvm (AfwAllah) also computes exact values for six summands, for N ≤ 10. They are inside Erlbacher's range, so nothing changes; a mention would be complete.
- van Doorn, arXiv:2605.00040, which settles the convention on zero and negative b_i, is not cited. I recommend adding it.
- My earlier points on the vacuous case, the limits k ≥ 5 and N ≤ 31, the dependence on smaller values, and trust in drat-trim are covered.

## The six fixes

| Defect | State | What remains |
|---|---|---|
| 1. `check_all.sh` exit code | Fixed: false bounds, missing tables and missing chains give 123 | On a rejection it prints nothing for that k; the reason is only in `checked/` |
| 2. `compare.sh` with no data | Fixed: missing or short input gives a non-zero exit | `sort -nu` keeps one line per N, so a conflicting duplicate in `minimum.txt` is hidden. I added `23 1` for k = 8 and it still said EQUAL. Use `sort -n` |
| 3. `chain.py` false equality | Fixed: prints `g_5(15) <= 5` | See below |
| 4. `check.py` dropped clauses | Fixed: 0 of 1792 assignments and 0 of 100 formulas disagree; 112 attack trials, 0 unexpected | Nothing |
| 5. `search.cpp` resume | Fixed: a cut line, a missing final newline and a size that does not match its witness are refused | A size that is too small but has a matching witness is still trusted. This is inherent in resuming |
| 6. `witnesses.py` empty file | Fixed: empty files and gaps in N are refused | With no arguments it prints `failures 0` and exits 0. A file that ends early passes |

**Is the `chain.py` repair honest?** Yes. "=" is printed only after a SAT answer, and there it is exact: the recorded number is a proved lower bound on the omissions, and the solver found a set that reaches it. "<=" is all that an UNSAT answer proves. This matches the README, which speaks of "the upper bound proved by the second program". One limit remains: after a drop in g, every later bound is one too high, as for k = 5 from N = 15. No row for k = 6 to 10 drops up to N = 23, but this matters if the table is extended.

## Following "How to check" from a clean copy

- `witnesses.py`: 115 OK, 0 failures. `brute.py 7 9`: agrees.
- `search.cpp`: compiles; k = 7 up to N = 20 gives the same values (run with 2 threads instead of 8).
- `check.py chains/k7 7 TOOLS 20 12`: accepted.
- `controls.sh`: 8 of 8 OK.

Chains from `data/chains.tar.xz`, each run limited to ten minutes:

| k | Verified up to | Result |
|---|---|---|
| 10 | N = 23 | g_10(23) ≤ 19 accepted |
| 9 | N = 23 | g_9(23) ≤ 17 accepted |
| 8 | N = 23 | g_8(23) ≤ 15 accepted |
| 7 | N = 22 | 11 steps verified; the N = 23 step did not finish |
| 6 | N = 20 | 13 steps verified; the N = 21 step did not finish, nor in a second run of that step alone (8 minutes) |

So I have not verified the certificates for g_6(21), g_6(22) and g_6(23), which are the three new values for k = 6, nor for g_7(23). The bound for N = 22 follows from the N = 21 step. No step failed; these ran out of time. My own program had already proved those four upper bounds in round 1 without SAT.

If `check.py` is killed, it leaves its temporary folder, with a proof that can be large, in the current directory.

## Private information

- No home paths, machine names, addresses or credentials were found in the files or in the archive's contents. Private paths were removed from `review/data/attacks.log`; that is the only change in it.
- The archive records the owner name `mathmining` for every file. If that is not wanted, create it with `--owner=0 --group=0 --numeric-owner`.
- I did not look at the git metadata. The author name and e-mail address of the commits should be checked before the push.

## Reviewer files that no longer run as published

- `review/attacks/dropped_clause.py` stops with an AssertionError on the repaired `check.py`, because it looks for the old line.
- `review/attacks/attacks.py` expects chains that end at N = 13, 14 and 17, not the published ones.
- `review/data/k5.log` still contains `g_5(15) = 5`, printed by the old `chain.py`. The first report explains it.

A line in the README saying that `review/` documents the state before the fixes would be enough.
