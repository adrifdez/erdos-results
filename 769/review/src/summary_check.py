import os
import re
import sys


def header_of(path):
    with open(path, "rb") as handle:
        first = handle.readline().split()
    return tuple(int(token) for token in first)


def main():
    directory, dim, claimed_bound = sys.argv[1], int(sys.argv[2]), int(sys.argv[3])
    modulus = 2**dim - 1
    problems = []
    names = sorted(os.listdir(directory))
    data_files = {}
    for name in names:
        match = re.fullmatch(r"r(\d+)\.txt", name)
        if match:
            data_files[int(match.group(1))] = name
    extra = [n for n in names if not re.fullmatch(r"r(\d+)\.txt", n) and n != "summary.txt"]
    if sorted(data_files) != list(range(modulus)):
        problems.append(f"residue files present: {sorted(data_files)}")
    summary = {}
    with open(os.path.join(directory, "summary.txt")) as handle:
        for line in handle:
            if not line.strip():
                continue
            r, size, box = (int(token) for token in line.split())
            if r in summary:
                problems.append(f"duplicate summary row {r}")
            summary[r] = (size, box)
    if sorted(summary) != list(range(modulus)):
        problems.append("summary does not list every residue exactly once")
    sizes = {}
    for r in range(modulus):
        name = data_files.get(r)
        if name is None:
            continue
        header_dim, box, size = header_of(os.path.join(directory, name))
        if header_dim != dim:
            problems.append(f"r={r} header dimension {header_dim}")
        if size % modulus != r:
            problems.append(f"r={r} size {size} has residue {size % modulus}")
        if summary.get(r) != (size, box):
            problems.append(f"r={r} summary {summary.get(r)} != header {(size, box)}")
        sizes[r] = size
    worst_residue = max(sizes, key=lambda r: sizes[r])
    worst = sizes[worst_residue]
    formula_bound = worst - modulus + 1
    reachable_limit = worst + 3 * modulus
    missing_classes = [r for r in range(modulus) if r not in sizes]
    if missing_classes:
        problems.append(f"no dissection for residues {missing_classes}: no finite bound follows")
    unreachable = [k for k in range(1, reachable_limit) if k < sizes.get(k % modulus, reachable_limit)]
    brute_bound = max(unreachable) + 1 if unreachable else 1
    if formula_bound != claimed_bound:
        problems.append(f"formula bound {formula_bound} != claimed {claimed_bound}")
    if brute_bound != claimed_bound:
        problems.append(f"brute-force bound {brute_bound} != claimed {claimed_bound}")
    status = "PASS" if not problems else "FAIL"
    print(
        f"{status} dir={directory} n={dim} M={modulus} classes={len(sizes)} W={worst} at r={worst_residue} "
        f"W-M+1={formula_bound} brute={brute_bound} claimed={claimed_bound} sum_sizes={sum(sizes.values())} "
        f"extra_files={extra}"
    )
    for problem in problems:
        print(f"  problem: {problem}")
    return 0 if not problems else 1


if __name__ == "__main__":
    sys.exit(main())
