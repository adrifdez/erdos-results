import re
from pathlib import Path

truth = {}
for line in Path("brute.log").read_text().splitlines():
    found = re.match(r"n=(\d+) f=(\d+) K: ([\d ]+)$", line)
    if found:
        size = int(found[1]) - 1
        values = list(map(int, found[3].split()))
        assert int(found[2]) == min(s + k for s, k in enumerate(values, 1))
        for s, k in enumerate(values, 1):
            truth[size, s] = k


def read(paths):
    table = {}
    for path in paths:
        for line in path.read_text().splitlines():
            found = re.match(r"SAT s=(\d+) N=(\d+) k=(\d+) ", line)
            if found:
                s, size, k = map(int, found.groups())
                assert table.setdefault((size, s), k) == k
    return table


windows = read([*Path("small").glob("w*.log"), *Path("big").glob("w*.log")])
descending = read([*Path("small").glob("d*.log"), *Path("big").glob("[de]*.log")])
search = {}
for path in Path("small").glob("h*.log"):
    text = path.read_text()
    s = int(re.match(r"s=(\d+)", text)[1])
    for size, k in re.findall(r" (\d+):(\d+)", text):
        search[int(size), s] = int(k)
for name, table in {"windows": windows, "descending": descending}.items():
    for other_name, other in {"brute": truth, "hitting": search}.items():
        common = table.keys() & other.keys()
        print(name, other_name, "compared", len(common), "largest N", max(size for size, _ in common), "different", [key for key in common if table[key] != other[key]])
missing = [key for key in truth if key not in windows and truth[key] != 0]
print("brute cells with K>0 not covered by windows", missing)
print("s=1 formula", all(k == 2 * size - 3 for (size, s), k in truth.items() if s == 1 and size >= 2))
