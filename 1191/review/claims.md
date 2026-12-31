# Claims to check: Erdős problem 1191, ρ_35

## Definition

A Golomb ruler with n + 1 marks is a list of integers 0 = b_0 < b_1 < … < b_n whose positive differences b_j − b_i (i < j) are pairwise distinct. For n ≥ 1,

ρ_n = min over all Golomb rulers with n + 1 marks of max_{1≤k≤n} b_k / k².

This is the finite quantity Λ_n(0) of the erdosproblemaday.com report on problem 1191.

## Published values (for controls)

- ρ_n = 1 for 1 ≤ n ≤ 12.
- ρ_21 = ρ_22 = 147/128, ρ_23 = 94/81, ρ_24 = 341/288, ρ_25 = 695/576, ρ_26 = 206/169, ρ_27 = 149/121, ρ_28 = 61/49, ρ_29 = 495/392, ρ_30 = 185/144, ρ_31 = 1013/784, ρ_32 = 885/676, ρ_33 = 1112/841, ρ_34 = 1201/900.
- Published bounds for n = 35: 162/121 < ρ_35 ≤ 1290/961.

## Claim

**ρ_35 = 1290/961** (≈ 1.342352).

That is: (a) the ruler below is a Golomb ruler with 36 marks and max_{1≤k≤35} b_k/k² = 1290/961, attained at k = 31; and (b) no Golomb ruler with 36 marks has max_{1≤k≤35} b_k/k² < 1290/961.

Witness (b_0 … b_35):

0 1 4 10 15 17 38 50 58 77 122 147 183 212 242 264 327 383 427 458 482 561 649 675 717 813 845 937 1003 1113 1204 1290 1343 1459 1541 1619
