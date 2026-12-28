import sys

name = sys.argv[1]
graphs = open(name).read().split()
slice_of = dict(line.split() for line in open("bases.can"))
done = set(open("done.txt").read().split())
found = set(tuple(line.split()) for line in open("found.txt"))
ramsey = set(open("ram1.can").read().split())
via_ramsey = {int(x) for x in open(name + ".r")}
expected = {}
unknown_base = 0
for line in open(name + ".j"):
    base, index = line.split()
    where = slice_of.get(base)
    if where is None:
        unknown_base += 1
        continue
    expected.setdefault(int(index), set()).add(where)
missing_ramsey = [i for i in via_ramsey if graphs[i] not in ramsey]
checked = absent = pending = reachable = 0
examples = []
for index, slices in expected.items():
    for where in slices:
        if where not in done:
            pending += 1
            continue
        checked += 1
        if (graphs[index], where) not in found:
            absent += 1
            examples.append((graphs[index], where))
decided = {i for i, s in expected.items() if s & done}
nowhere = [i for i in range(len(graphs)) if i not in expected and i not in via_ramsey]
print(f"graphs {len(graphs)} via-ramsey {len(via_ramsey)} missing-ramsey {len(missing_ramsey)} "
      f"with a finished slice {len(decided)} (graph,slice) checked {checked} absent {absent} pending {pending} "
      f"unknown bases {unknown_base} without decomposition {len(nowhere)}")
print(examples[:5])
