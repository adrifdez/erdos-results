import os
import shutil
import subprocess
import sys


def parse_graph6(line):
    data = line.strip().encode()
    if data[0] == 126:
        n = ((data[1] - 63) << 12) | ((data[2] - 63) << 6) | (data[3] - 63)
        body = data[4:]
    else:
        n = data[0] - 63
        body = data[1:]
    bits = []
    for c in body:
        value = c - 63
        if value < 0 or value > 63:
            raise ValueError("bad graph6 character")
        bits.extend((value >> (5 - i)) & 1 for i in range(6))
    needed = n * (n - 1) // 2
    if len(body) != (needed + 5) // 6:
        raise ValueError("bad graph6 length")
    adjacency = [0] * n
    k = 0
    for j in range(1, n):
        for i in range(j):
            if bits[k]:
                adjacency[i] |= 1 << j
                adjacency[j] |= 1 << i
            k += 1
    return n, adjacency


def complement(n, adjacency):
    full = (1 << n) - 1
    return [full & ~adjacency[v] & ~(1 << v) for v in range(n)]


def members(mask):
    while mask:
        low = mask & -mask
        yield low.bit_length() - 1
        mask ^= low


def has_sparse_p_set(n, adjacency, p, q):
    if n < p:
        return False
    co = complement(n, adjacency)
    target = p * (p - 1) // 2 - q + 1

    def search(chosen, size, g_edges, f_edges, candidates):
        if g_edges >= q:
            return False
        if size == p:
            return True
        remaining = p - size
        if candidates.bit_count() < remaining:
            return False
        gains = sorted(
            ((co[w] & chosen).bit_count() + min((co[w] & candidates).bit_count(), remaining - 1)
             for w in members(candidates)),
            reverse=True,
        )
        if f_edges + sum(gains[:remaining]) < target:
            return False
        for w in members(candidates):
            later = candidates & ~((1 << (w + 1)) - 1)
            if later.bit_count() < remaining - 1:
                break
            if search(chosen | (1 << w), size + 1, g_edges + (adjacency[w] & chosen).bit_count(),
                      f_edges + (co[w] & chosen).bit_count(), later):
                return True
        return False

    return search(0, 0, 0, 0, (1 << n) - 1)


def has_clique(adjacency, candidates, k):
    if k == 0:
        return True
    if candidates.bit_count() < k:
        return False
    uncoloured = candidates
    colours = 0
    order = []
    while uncoloured:
        colours += 1
        available = uncoloured
        while available:
            v = (available & -available).bit_length() - 1
            available &= ~adjacency[v] & ~(1 << v)
            uncoloured &= ~(1 << v)
            order.append((v, colours))
    if colours < k:
        return False
    remaining = candidates
    for v, colour in reversed(order):
        if colour < k:
            return False
        if has_clique(adjacency, remaining & adjacency[v], k - 1):
            return True
        remaining &= ~(1 << v)
    return False


def is_dense_and_clique_free(n, adjacency, p, q, m):
    return not has_sparse_p_set(n, adjacency, p, q) and not has_clique(adjacency, (1 << n) - 1, m + 1)


def complement_is_cliques_and_pentagons(n, adjacency):
    co = complement(n, adjacency)
    seen = 0
    for start in range(n):
        if seen >> start & 1:
            continue
        component = 1 << start
        frontier = component
        while frontier:
            reach = 0
            for v in members(frontier):
                reach |= co[v]
            frontier = reach & ~component
            component |= reach
        seen |= component
        size = component.bit_count()
        degrees = [(co[v] & component).bit_count() for v in members(component)]
        if all(d == size - 1 for d in degrees):
            continue
        if size == 5 and all(d == 2 for d in degrees):
            continue
        return False
    return True


def canonical_forms(lines):
    labelg = shutil.which("nauty-labelg") or shutil.which("labelg")
    if not labelg:
        return None
    result = subprocess.run([labelg, "-q"], input="".join(line + "\n" for line in lines),
                            capture_output=True, text=True, check=True)
    return result.stdout.split()


def self_test(trials):
    import itertools
    import random

    rng = random.Random(667)
    for _ in range(trials):
        n = rng.randint(1, 11)
        density = rng.random()
        adjacency = [0] * n
        for i, j in itertools.combinations(range(n), 2):
            if rng.random() < density:
                adjacency[i] |= 1 << j
                adjacency[j] |= 1 << i
        p = rng.randint(3, 7)
        q = rng.randint(0, p * (p - 1) // 2)
        k = rng.randint(2, 6)
        edges = lambda s: sum(1 for i, j in itertools.combinations(s, 2) if adjacency[i] >> j & 1)
        sparse = any(edges(s) < q for s in itertools.combinations(range(n), p))
        clique = any(edges(s) == k * (k - 1) // 2 for s in itertools.combinations(range(n), k))
        if sparse != has_sparse_p_set(n, adjacency, p, q):
            raise SystemExit(f"self-test failed: sparse set n={n} p={p} q={q}")
        if clique != has_clique(adjacency, (1 << n) - 1, k):
            raise SystemExit(f"self-test failed: clique n={n} k={k}")
    print(f"self-test passed on {trials} random graphs")
    return 0


def main():
    if len(sys.argv) > 1 and sys.argv[1] == "--self-test":
        return self_test(int(sys.argv[2]) if len(sys.argv) > 2 else 3000)
    out = sys.argv[1] if len(sys.argv) > 1 else "out"
    table = os.path.join(out, "table.txt")
    failures = 0
    with open(table) as handle:
        rows = [line.split() for line in handle if line.strip() and not line.startswith("#")]
    for row in rows:
        p, q, m, big_n = (int(x) for x in row[:4])
        count, witness = row[4], row[5]
        path = os.path.join(out, "extremal", f"p{p}_q{q}_m{m}.g6")
        with open(path) as handle:
            lines = [line.strip() for line in handle if line.strip()]
        problems = []
        if count != "-" and int(count) != len(lines):
            problems.append(f"count {count} but file has {len(lines)}")
        if witness not in lines:
            problems.append("witness not in extremal file")
        special = 0
        for line in lines:
            n, adjacency = parse_graph6(line)
            if n != big_n - 1:
                problems.append(f"graph with {n} vertices")
            if not is_dense_and_clique_free(n, adjacency, p, q, m):
                problems.append(f"graph fails the definition: {line}")
            if complement_is_cliques_and_pentagons(n, adjacency):
                special += 1
        forms = canonical_forms(lines)
        if forms is None:
            iso = "isomorphism check skipped"
        elif len(set(forms)) != len(forms):
            problems.append("two extremal graphs are isomorphic")
            iso = "isomorphic pair found"
        else:
            iso = "pairwise non-isomorphic"
        verdict = "ok" if not problems else "FAIL " + "; ".join(problems[:3])
        print(f"{p} {q} {m} N={big_n} graphs={len(lines)} {iso} "
              f"complement_of_cliques_and_C5={special} {verdict}")
        failures += bool(problems)
    print(f"{len(rows)} rows checked, {failures} with failures")
    return 1 if failures else 0


if __name__ == "__main__":
    sys.exit(main())
