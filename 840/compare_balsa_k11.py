import sys

FULL_K11 = 66
NONE_STATEMENTS = [(23, 19), (24, 17), (25, 15), (27, 14), (29, 12), (30, 11), (31, 10), (33, 9), (35, 8), (37, 6), (43, 4), (51, 3), (56, 2), (64, 1), (71, 0)]
WITNESS_STATEMENTS = [(38, 5), (44, 4), (72, 0)]


def read_g(path):
    g = {}
    for line in open(path):
        parts = line.split()
        if parts and parts[0].isdigit():
            g[int(parts[0])] = int(parts[1])
    return g


def main(path):
    g = read_g(path)
    problems = 0
    for diameter, excess in NONE_STATEMENTS:
        best = max(value for d, value in g.items() if d <= diameter)
        holds = best < FULL_K11 - excess
        tight = best == FULL_K11 - excess - 1
        problems += not holds
        print(f"none D<={diameter} E<={excess}: our max g = {best}, needs < {FULL_K11 - excess}: {'agrees' if holds else 'CONTRADICTS'}{' (tight)' if tight else ''}")
    for diameter, excess in WITNESS_STATEMENTS:
        holds = g[diameter] >= FULL_K11 - excess
        problems += not holds
        print(f"witness D={diameter} E={excess}: our g = {g[diameter]}: {'agrees' if holds else 'CONTRADICTS'}")
    print(f"problems: {problems}")
    print("RESULT", "EQUAL" if problems == 0 else "DIFFERENT")
    return problems


if __name__ == "__main__":
    sys.exit(1 if main(sys.argv[1] if len(sys.argv) > 1 else "data/first/k11.txt") else 0)
