import sys

sys.path.insert(0, ".")
from check_cover import first_uncovered, first_uncovered_trial

PUBLISHED = {
    1: (3, [0]),
    2: (8, [0, 1]),
    3: (14, [0, 1, 7]),
    4: (26, [0, 2, 3, 5]),
    5: (39, [0, 1, 2, 5, 24]),
    6: (94, [0, 2, 3, 4, 5, 7]),
    7: (118, [0, 2, 3, 4, 5, 7, 93]),
    8: (149, [0, 2, 3, 7, 18, 25, 34, 35]),
    9: (179, [0, 2, 3, 10, 15, 18, 19, 35, 82]),
    10: (302, [0, 1, 4, 5, 8, 9, 72, 73, 86, 87]),
    11: (395, [0, 1, 2, 4, 5, 9, 58, 73, 77, 104, 216]),
    12: (534, [0, 1, 2, 5, 6, 8, 9, 55, 59, 63, 64, 166]),
    13: (591, [0, 1, 3, 4, 7, 11, 22, 32, 75, 96, 104, 107, 370]),
    14: (802, [0, 1, 7, 8, 9, 26, 32, 36, 41, 59, 95, 108, 243, 310]),
    15: (958, [0, 1, 2, 8, 9, 10, 16, 17, 63, 79, 174, 175, 333, 341, 532]),
    16: (1271, [0, 1, 5, 7, 8, 14, 16, 17, 21, 25, 45, 60, 144, 206, 208, 279]),
}

for k, (m, shifts) in PUBLISHED.items():
    assert len(set(shifts)) == k
    hole = first_uncovered(shifts, m + 1)
    hole_trial = first_uncovered_trial(shifts, m + 1)
    print(f"k={k} M={m} witness_covers_to_M={hole is None or hole > m} first_hole={hole} trial_first_hole={hole_trial}")
