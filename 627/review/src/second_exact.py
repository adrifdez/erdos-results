graphs = open("s3.can").read().split()
done = set(open("s2.finished").read().split())
predicted = {}
for line in open("s3.j"):
    base, index = line.split()
    if base in done:
        predicted.setdefault(base, set()).add(graphs[int(index)])
produced = {}
for line in open("s2.out"):
    base, graph = line.split()
    produced.setdefault(base, set()).add(graph)
same = sum(predicted.get(b, set()) == produced.get(b, set()) for b in done)
print(f"bases {len(done)} with identical predicted and produced sets {same}")
