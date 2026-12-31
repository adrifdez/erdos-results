import json
import sys


def load_table(paths):
    table = {}
    for path in paths:
        with open(path) as handle:
            for line in handle:
                parts = line.split()
                if len(parts) == 2:
                    table[int(parts[0])] = int(parts[1])
    return table


def main():
    state_path = sys.argv[1]
    table = load_table(sys.argv[2:])
    agree = disagree = 0
    with open(state_path) as handle:
        for line in handle:
            record = json.loads(line)
            n = record["N"]
            if n not in table:
                continue
            if record["f"] == table[n]:
                agree += 1
            else:
                disagree += 1
                print(f"MISMATCH N={n} computed={record['f']} public={table[n]}")
    print(f"agree {agree} disagree {disagree}")
    sys.exit(1 if disagree else 0)


if __name__ == "__main__":
    main()
