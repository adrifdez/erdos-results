# Claims to check: Erdős problem 1194, exact values of R_N for N ≥ 72

## Definitions

A ruler is a finite set B ⊂ ℤ≥0 with 0 ∈ B whose positive differences are all distinct (a Golomb ruler). B covers N if every d = 1, …, N is the difference of two marks. For such d, h_B(d) is the larger mark of the unique pair at distance d. The score of B at N is max_{1≤d≤N} (h_B(d) + 1)/d, and R_N is the least score over all rulers that cover N. R_N is non-decreasing in N, because a ruler covering N + 1 covers N with a score no larger.

## Published values, for controls

- R_14 = 45/14, R_35 = 86/11, R_44 = 133/17, R_45 = 8, R_50 = 421/47, R_56 = 285/28, R_60 = … = R_65 = 11 (Bitmatico, erdosproblemaday.com submission fgen82, values for N ≤ 65).
- R_66 = 403/33, witness 0 1 4 11 17 19 39 44 53 65 94 124 182 219 242 266 298 329 374 425 620 677 739 805 (J. Beltran, submission scwj5e).
- R_67 = … = R_71 = 99/8, witness 0 2 8 9 13 29 32 47 57 69 83 100 135 197 230 276 341 383 446 487 545 595 654 727 791, and R_72 > 99/8 (same submission).
- Small values: R_1 … R_19 = 2, 2, 2, 2, 13/5, 13/5, 13/5, 21/8, 21/8, 31/10, 31/10, 31/10, 31/10, 45/14, 23/7, 62/15, 62/15, 31/7, 19/4.

## Claims

| N | claimed R_N | witness ruler (marks) | where the score is attained |
|---|---|---|---|
| 72 | 833/65 | 0 2 8 9 13 29 32 47 57 69 83 100 133 199 240 350 408 443 485 531 593 645 704 767 832 904 | d = 65 (h = 832) |
| 73 | 881/67 | 0 6 7 9 26 37 41 51 59 64 80 129 141 177 201 296 358 424 470 510 557 626 682 750 813 880 | d = 67 (h = 880) |
| 74 | 881/67 | the same ruler as for N = 73 | d = 67 |
| 75 | 309/23 | 0 2 8 9 13 29 32 47 57 69 83 100 135 177 239 272 344 385 443 506 571 617 667 726 790 905 978 | d = 46 (h = 617) |
| 76 | 987/73 | 0 2 8 9 13 29 32 47 57 69 83 100 133 196 255 290 332 378 440 506 547 605 657 776 841 913 986 | d = 73 (h = 986) |
| 77 | 987/73 | the same ruler as for N = 76 | d = 73 |
| 78 | 625/46 | 0 4 11 12 14 33 38 51 68 74 83 99 127 185 205 324 367 432 481 523 578 624 676 753 820 893 968 | d = 46 (h = 624) |
| 79 | 625/46 | the same ruler as for N = 78 | d = 46 |

More rows may be added while you work; they will be sent to you.

Each claim says two things: the witness ruler covers N and has the stated score at N, and no ruler that covers N has a smaller score. When a value repeats, the same witness, or another listed one, covers the larger N.

## What we ask

Try to refute any claim. Write your own programs from the definition; you are not given ours. Check each witness exactly. For the lower bounds, an exhaustive search that you derive and justify yourself is the main test; state every reduction you use and prove it. Run controls against the published values first, including ones that must fail. Report for each N what you checked, how, the node counts and times, and anything that disagrees.
