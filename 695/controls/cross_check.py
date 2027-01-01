import re
import sys
from pathlib import Path


def program1_levels(path):
    pattern = re.compile(r"^level j=(\d+) Y=(\d+) count=(\d+) min=(\d+)")
    levels = {}
    result = None
    for line in Path(path).read_text().splitlines():
        match = pattern.match(line)
        if match:
            j, y, count, least = map(int, match.groups())
            levels[j] = (y, count, least)
        if line.startswith("result "):
            result = int(line.split("M=")[1])
    return levels, result


def program2_levels(path):
    levels = {}
    result = None
    for line in Path(path).read_text().splitlines():
        parts = line.split()
        if parts[:1] == ["level"] and len(parts) == 5:
            j, y, count, least = map(int, parts[1:])
            levels[j] = (y, count, least)
        if line.startswith("answer M_23 = "):
            result = int(line.split("= ")[1])
    return levels, result


def program2_members(path):
    members = {}
    for line in Path(path).read_text().splitlines():
        head, _, tail = line.partition(":")
        parts = head.split()
        if parts[:1] == ["members"]:
            values = [int(x) for x in tail.split()]
            if len(values) != int(parts[2]):
                sys.exit(f"member list of level {parts[1]} has wrong length")
            members[int(parts[1])] = set(values)
    return members


def claimed_counts(path):
    counts = {}
    for line in Path(path).read_text().splitlines():
        parts = line.split()
        if len(parts) == 3:
            j, y, count = map(int, parts)
            counts[j] = (y, count)
    return counts


def main():
    p1_path, p2_summary, p2_top, claims_path, *referee_sets = sys.argv[1:]
    p1, p1_result = program1_levels(p1_path)
    p2, p2_result = program2_levels(p2_summary)
    members = program2_members(p2_top)
    claims = claimed_counts(claims_path)
    failures = 0
    expected_levels = set(range(1, 24))
    for name, table in (("program 1", p1), ("program 2", p2), ("claims", claims)):
        if set(table) != expected_levels:
            print(f"FAIL {name} levels {sorted(table)}")
            failures += 1
    for j in sorted(expected_levels & set(p1) & set(p2)):
        same = p1[j] == p2[j] and claims.get(j) == p1[j][:2]
        print(f"level {j} Y={p1[j][0]} count={p1[j][1]} min={p1[j][2]} {'equal' if same else 'DIFFER'}")
        failures += not same
    answer_ok = p1_result == p2_result == 2957807053316399
    print(f"answer program1={p1_result} program2={p2_result} {'equal' if answer_ok else 'DIFFER'}")
    failures += not answer_ok
    for j, count_row in sorted(p2.items()):
        if j in members:
            ok = len(members[j]) == count_row[1] and min(members[j]) == count_row[2]
            print(f"members level {j} size={len(members[j])} min={min(members[j])} {'consistent' if ok else 'INCONSISTENT'}")
            failures += not ok
    for path in referee_sets:
        j = int(re.search(r"S(\d+)\.txt$", path).group(1))
        referee = {int(x) for x in Path(path).read_text().split()}
        ok = referee == members.get(j)
        print(f"referee set level {j} size={len(referee)} {'equal' if ok else 'DIFFER'}")
        failures += not ok
    print("PASS" if failures == 0 else f"FAIL {failures}")
    sys.exit(1 if failures else 0)


if __name__ == "__main__":
    main()
