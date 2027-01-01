import re
import sys


def read_program1(path):
    text = open(path).read()
    hits = [(int(a), int(b)) for a, b in re.findall(r"hit ell=(\d+) X=(\d+)", text)]
    abs_c = int(re.search(r"^abs_c (\d+)", text, re.M).group(1))
    x1 = int(re.search(r"^x1 (\d+)", text, re.M).group(1))
    result = re.search(r"^RESULT k=(\d+) solutions=(\d+)$", text, re.M)
    return {"hits": hits, "abs_c": abs_c, "x1": x1, "k": int(result.group(1)), "solutions": int(result.group(2))}


def read_program2(path):
    text = open(path).read()
    hits = [(int(a), int(b)) for a, b in re.findall(r"hit l (\d+) X (\d+)", text)]
    low = int(re.search(r"Lo (\d+) <= l\*X\^2", text).group(1))
    high = int(re.search(r"<= Hi (\d+)", text).group(1))
    big_x1 = int(re.search(r"^X1 (\d+)", text, re.M).group(1))
    x1 = int(re.search(r"^x1 (\d+)", text, re.M).group(1))
    abs_c = int(re.search(r"^\|c\| (\d+)", text, re.M).group(1))
    result = re.search(r"^RESULT k=(\d+) solutions=(\d+)$", text, re.M)
    return {"hits": hits, "low": low, "high": high, "X1": big_x1, "x1": x1, "abs_c": abs_c,
            "k": int(result.group(1)), "solutions": int(result.group(2))}


def main(path1, path2):
    first = read_program1(path1)
    second = read_program2(path2)
    failures = []
    if first["k"] != second["k"]:
        failures.append("different k")
    if first["abs_c"] != second["abs_c"]:
        failures.append("different |c|")
    if second["low"] != second["abs_c"] + 1:
        failures.append("program 2 window does not start at |c| + 1")
    shared = sorted((l, x) for l, x in first["hits"] if x >= second["X1"] and second["low"] <= l * x * x <= second["high"])
    if shared != sorted(second["hits"]):
        failures.append(f"hits differ on the shared range: program 1 {shared}, program 2 {sorted(second['hits'])}")
    if first["solutions"] != second["solutions"]:
        failures.append("different solution counts")
    print(f"k {first['k']}")
    print(f"program 1: x1 {first['x1']}, window hits {len(first['hits'])}, solutions {first['solutions']}")
    print(f"program 2: x1 {second['x1']}, window hits {len(second['hits'])}, solutions {second['solutions']}")
    print(f"program 1 hits with X >= {second['X1']} inside program 2's window: {len(shared)}")
    for l, x in shared:
        print(f"  l {l} X {x}")
    print("FAIL " + "; ".join(failures) if failures else "PASS")
    return 1 if failures else 0


if __name__ == "__main__":
    sys.exit(main(sys.argv[1], sys.argv[2]))
