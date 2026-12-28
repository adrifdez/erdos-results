import sys

graphs = open("s2.can").read().split()
outputs = {}
for line in open("s2.out"):
    base, graph = line.split()
    outputs.setdefault(base, set()).add(graph)
done = set(open("s2.finished").read().split())
checked = absent = 0
examples = []
seen = set()
for line in open("s2.j"):
    base, index = line.split()
    if base not in done:
        continue
    checked += 1
    seen.add(int(index))
    if graphs[int(index)] not in outputs.get(base, set()):
        absent += 1
        examples.append((base, graphs[int(index)]))
print(f"bases finished {len(done)} pairs checked {checked} distinct graphs {len(seen)} absent {absent}")
print(examples[:5])
union = set().union(*outputs.values()) if outputs else set()
extra = sorted(union - set(open("found.can").read().split()) - set(open("ram2.can").read().split()))
print(f"distinct graphs produced {len(union)} not in the snapshot of the first program {len(extra)}")
open("s2.extra", "w").write("".join(g + "\n" for g in extra))
