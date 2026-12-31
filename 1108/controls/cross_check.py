import re
import sys
from pathlib import Path

RESULT = re.compile(r"^RESULT N=(\d+) bound=(\d+) survivors=(\d+) inconsistent=(\d+) hits=(\d+) ", re.M)
HIT = re.compile(r"^HIT N=(\d+) m=(\d+) S=([\d,]+)$", re.M)


def first(path):
    text = Path(path).read_text()
    result = RESULT.search(text)
    if not result:
        return None
    hits = sorted((int(m), tuple(map(int, s.split(",")))) for _, m, s in HIT.findall(text))
    return {"bound": int(result.group(2)), "count": int(result.group(3)), "hits": hits}


def second(path):
    lines = Path(path).read_text().split("\n")
    if "complete" not in lines:
        return None
    fields = {}
    hits = []
    for line in lines:
        parts = line.split()
        if len(parts) >= 2 and parts[0] in {"B", "P", "C", "powerful_count"}:
            fields[parts[0]] = int(parts[1])
        if parts and parts[0] == "powerful":
            m = int(parts[1])
            indices = tuple(sorted(int(x) for x in re.findall(r"\d+", " ".join(parts[2:]))))
            hits.append((m, indices))
    return {"bound": fields.get("B"), "count": fields.get("C"), "hits": sorted(hits), "powerful_count": fields.get("powerful_count")}


def main(first_dir, second_dir, numbers):
    ok = True
    for n in numbers:
        a = first(Path(first_dir) / f"n{n}.txt")
        b = second(Path(second_dir) / f"N{n}.txt")
        same = a is not None and b is not None and a["bound"] == b["bound"] and a["count"] == b["count"] and a["hits"] == b["hits"] and b["powerful_count"] == len(b["hits"])
        ok = ok and same
        if a is None or b is None:
            print(f"N={n} missing output")
            continue
        print(f"N={n} bound {a['bound']} {b['bound']} survivors {a['count']} C {b['count']} hits {len(a['hits'])} {len(b['hits'])} {'SAME' if same else 'DIFFERENT'}")
    print("PASS" if ok else "FAIL")
    return ok


if __name__ == "__main__":
    sys.exit(0 if main(sys.argv[1], sys.argv[2], [int(x) for x in sys.argv[3].split(",")]) else 1)
