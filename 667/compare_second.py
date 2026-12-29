import os
import sys
import tarfile
from pathlib import Path

HERE = Path(__file__).resolve().parent


def main():
    if len(sys.argv) != 2:
        sys.exit("usage: python3 compare_second.py OUT_FOLDER_OF_A_RUN_OF_second/run.sh")
    out = Path(sys.argv[1])
    published = {}
    with open(HERE / "data" / "table.txt") as handle:
        for line in handle:
            fields = line.split()
            published[tuple(fields[:3])] = fields[3:5]
    with tarfile.open(HERE / "data" / "extremal.tar.xz") as archive:
        lists = {os.path.basename(member.name): sorted(archive.extractfile(member).read().decode().split())
                 for member in archive.getmembers() if member.isfile()}
    rows = [line.split() for line in (out / "table.txt").read_text().splitlines() if line.strip()]
    failures = 0
    for fields in rows:
        key, values = tuple(fields[:3]), fields[3:5]
        name = f"p{key[0]}_q{key[1]}_m{key[2]}.g6"
        fresh = sorted((out / "extremal" / name).read_text().split())
        problems = []
        if key not in published:
            problems.append("cell not in data/table.txt")
        elif values != published[key]:
            problems.append(f"N and count {values} differ from {published[key]}")
        if fresh != lists.get(name):
            problems.append("list of extremal graphs differs")
        failures += bool(problems)
        print(f"{'SAME' if not problems else 'DIFFERENT'} {' '.join(key)} N={values[0]} count={values[1]}"
              + ("" if not problems else ": " + "; ".join(problems)))
    print(f"RESULT {len(rows) - failures}/{len(rows)} cells identical to data/table.txt and data/extremal.tar.xz")
    sys.exit(1 if failures or not rows else 0)


if __name__ == "__main__":
    main()
