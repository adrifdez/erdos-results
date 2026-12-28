import glob
import os
import sys


def first_claims(directory):
    for path in sorted(glob.glob(os.path.join(directory, "n*_r*.txt"))):
        fields = {}
        witness = None
        with open(path) as handle:
            for raw in handle:
                parts = raw.split()
                if not parts:
                    continue
                if parts[0] in ("n", "r", "M", "pi"):
                    fields[parts[0]] = int(parts[1])
                elif parts[0] == "witness":
                    witness = [int(v) for v in parts[1:]]
        yield os.path.basename(path), fields["n"], fields["r"], fields["M"], witness


def second_claims(directory):
    for path in sorted(glob.glob(os.path.join(directory, "n*.txt"))):
        with open(path) as handle:
            for raw in handle:
                head = raw.split("|")[0].split()
                if len(head) < 3:
                    continue
                n, r, M = int(head[0]), int(head[1]), int(head[2])
                yield f"second:{n}:{r}", n, r, M, [int(v) for v in head[3:]]


def main():
    kind, directory = sys.argv[1], sys.argv[2]
    source = first_claims(directory) if kind == "first" else second_claims(directory)
    for tag, n, r, M, witness in source:
        print(tag, n, r, M, len(witness), *witness)


if __name__ == "__main__":
    main()
