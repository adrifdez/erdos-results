import argparse
import itertools
import json
import math
import os
import sys
from functools import lru_cache


def parse_graph6(text):
    text = text.strip()
    if not text or text[0] == "~":
        raise ValueError("unsupported graph6 string")
    n = ord(text[0]) - 63
    needed = (n * (n - 1) // 2 + 5) // 6
    body = text[1:]
    if len(body) != needed or any(not 63 <= ord(c) <= 126 for c in body):
        raise ValueError("malformed graph6 string")
    bits = []
    for char in body:
        value = ord(char) - 63
        bits.extend((value >> shift) & 1 for shift in range(5, -1, -1))
    neighbours = [0] * n
    position = 0
    for j in range(1, n):
        for i in range(j):
            if bits[position]:
                neighbours[i] |= 1 << j
                neighbours[j] |= 1 << i
            position += 1
    if any(bits[position:]):
        raise ValueError("nonzero padding in graph6 string")
    return neighbours


def edges_in(neighbours, vertices):
    mask = 0
    for v in vertices:
        mask |= 1 << v
    return sum(bin(neighbours[v] & mask).count("1") for v in vertices) // 2


def sparsest_p_set(neighbours, p):
    n = len(neighbours)
    best = None
    for subset in itertools.combinations(range(n), p):
        count = edges_in(neighbours, subset)
        if best is None or count < best[0]:
            best = (count, subset)
    return best


def find_clique(neighbours, size):
    n = len(neighbours)

    def extend(clique, candidates):
        if len(clique) == size:
            return list(clique)
        while candidates:
            v = candidates.bit_length() - 1
            candidates &= ~(1 << v)
            found = extend(clique + [v], candidates & neighbours[v])
            if found:
                return found
        return None

    if size <= 0:
        return []
    return extend([], (1 << n) - 1)


def check_witness(neighbours, p, q, m):
    n = len(neighbours)
    reasons = []
    if n >= p:
        count, subset = sparsest_p_set(neighbours, p)
        if count < q:
            reasons.append(f"sparse p-set {list(subset)} with {count} < {q} edges")
    clique = find_clique(neighbours, m + 1)
    if clique is not None:
        reasons.append(f"clique K_{m + 1} on {sorted(clique)}")
    return reasons


def complement_components(neighbours):
    n = len(neighbours)
    full = (1 << n) - 1
    complement = [(full & ~neighbours[v]) & ~(1 << v) for v in range(n)]
    seen = 0
    components = []
    for start in range(n):
        if seen >> start & 1:
            continue
        stack = [start]
        members = 0
        while stack:
            v = stack.pop()
            if members >> v & 1:
                continue
            members |= 1 << v
            stack.extend(u for u in range(n) if complement[v] >> u & 1 and not members >> u & 1)
        seen |= members
        components.append([v for v in range(n) if members >> v & 1])
    return complement, components


def complement_structure(neighbours):
    complement, components = complement_components(neighbours)
    parts = []
    for members in components:
        size = len(members)
        degrees = [bin(complement[v]).count("1") for v in members]
        if all(d == size - 1 for d in degrees):
            parts.append(f"K{size}")
        elif size == 5 and all(d == 2 for d in degrees):
            parts.append("C5")
        else:
            return None
    return sorted(parts, key=lambda part: (part[0], -int(part[1:]) if part[0] == "K" else 0))


C5_EDGES_ON = (0, 0, 1, 2, 3, 5)


def max_edges_in_p_set(profile, p):
    clique_counts, c5_count = profile
    items = []
    for size, count in enumerate(clique_counts, start=2):
        items.extend([("K", size)] * count)
    items.extend([("C", 5)] * c5_count)
    best = [None] * (p + 1)
    best[0] = 0
    for kind, size in items:
        updated = list(best)
        for used in range(p + 1):
            if best[used] is None:
                continue
            for take in range(1, min(size, p - used) + 1):
                gain = take * (take - 1) // 2 if kind == "K" else C5_EDGES_ON[take]
                total = best[used] + gain
                if updated[used + take] is None or total > updated[used + take]:
                    updated[used + take] = total
        best = updated
    return max(value for value in best if value is not None)


@lru_cache(maxsize=None)
def construction_profiles(p):
    cap = p // 2
    results = []
    for clique_counts in itertools.product(range(cap + 1), repeat=max(0, p - 2)):
        for c5_count in range(cap + 1):
            profile = (clique_counts, c5_count)
            results.append((profile, max_edges_in_p_set(profile, p)))
    return results


def best_construction(p, q, m):
    allowed = p * (p - 1) // 2 - q
    best = (p - 1, ("trivial",))
    for (clique_counts, c5_count), max_edges in construction_profiles(p):
        if max_edges > allowed:
            continue
        cap = p // 2
        independence = sum(clique_counts) + 2 * c5_count
        if independence > m:
            continue
        vertices = sum(size * count for size, count in enumerate(clique_counts, start=2)) + 5 * c5_count
        open_sizes = [size for size, count in enumerate(clique_counts, start=2) if count == cap]
        best_clique = max(open_sizes + [1])
        budget = m - independence
        extra_c5 = 0
        if c5_count == cap and 2.5 > best_clique:
            extra_c5 = budget // 2
            budget -= 2 * extra_c5
        total = vertices + 5 * extra_c5 + best_clique * budget
        description = describe(clique_counts, c5_count, extra_c5, best_clique, budget)
        if total > best[0]:
            best = (total, description)
    return best


def describe(clique_counts, c5_count, extra_c5, best_clique, budget):
    parts = {}
    for size, count in enumerate(clique_counts, start=2):
        if count:
            parts[f"K{size}"] = parts.get(f"K{size}", 0) + count
    if budget:
        parts[f"K{best_clique}"] = parts.get(f"K{best_clique}", 0) + budget
    if c5_count + extra_c5:
        parts["C5"] = c5_count + extra_c5
    return tuple(f"{count}x{name}" for name, count in sorted(parts.items()))


def construction_graph(p, q, m):
    total, description = best_construction(p, q, m)
    sizes = []
    for item in description:
        if item == "trivial":
            return None
        count, name = item.split("x")
        sizes.extend([name] * int(count))
    n = 0
    blocks = []
    for name in sizes:
        size = 5 if name == "C5" else int(name[1:])
        blocks.append((name, list(range(n, n + size))))
        n += size
    complement = [0] * n
    for name, members in blocks:
        if name == "C5":
            for t in range(5):
                a, b = members[t], members[(t + 1) % 5]
                complement[a] |= 1 << b
                complement[b] |= 1 << a
        else:
            for a, b in itertools.combinations(members, 2):
                complement[a] |= 1 << b
                complement[b] |= 1 << a
    full = (1 << n) - 1
    return [(full & ~complement[v]) & ~(1 << v) for v in range(n)]


def read_table(path):
    rows = []
    with open(path) as handle:
        for line in handle:
            parts = line.split()
            if not parts:
                continue
            p, q, m, n = map(int, parts[:4])
            rows.append({"p": p, "q": q, "m": m, "N": n, "count": parts[4], "graph6": parts[5]})
    return rows


def load_cell(logs, p, q, m, n):
    path = os.path.join(logs, "cells", f"p{p}_q{q}_m{m}_n{n}.json")
    if not os.path.exists(path):
        return None
    with open(path) as handle:
        return json.load(handle)


def check_run(out, logs):
    failures = []
    report = []
    rows = read_table(os.path.join(out, "table.txt"))
    if not rows:
        failures.append("table is empty")
    keys = set()
    for row in rows:
        p, q, m, big_n = row["p"], row["q"], row["m"], row["N"]
        label = f"p={p} q={q} m={m} N={big_n}"
        if (p, q, m) in keys:
            failures.append(f"{label}: duplicate row")
        keys.add((p, q, m))
        try:
            neighbours = parse_graph6(row["graph6"])
        except ValueError as error:
            failures.append(f"{label}: {error}")
            continue
        if len(neighbours) != big_n - 1:
            failures.append(f"{label}: witness has {len(neighbours)} vertices, expected {big_n - 1}")
        reasons = check_witness(neighbours, p, q, m)
        if reasons:
            failures.append(f"{label}: witness rejected: {'; '.join(reasons)}")
        witness_file = os.path.join(out, "witnesses", f"p{p}_q{q}_m{m}.g6")
        if not os.path.exists(witness_file):
            failures.append(f"{label}: missing witness file")
        else:
            with open(witness_file) as handle:
                if handle.read().split()[0] != row["graph6"]:
                    failures.append(f"{label}: witness file differs from table")
        unsat = load_cell(logs, p, q, m, big_n)
        if unsat is None or unsat.get("status") != "UNSAT" or not unsat.get("proof_verified"):
            failures.append(f"{label}: no verified UNSAT record at n={big_n}")
        elif not unsat.get("cnf_sha256") or not unsat.get("proof_sha256"):
            failures.append(f"{label}: UNSAT record lacks hashes")
        structure = complement_structure(neighbours)
        construction_n, description = best_construction(p, q, m)
        if construction_n >= big_n:
            failures.append(f"{label}: construction {description} on {construction_n} vertices contradicts N")
        report.append({
            "p": p, "q": q, "m": m, "N": big_n,
            "witness_complement": " + ".join(structure) if structure else "other",
            "construction_n": construction_n,
            "construction": " + ".join(description),
            "construction_extremal": construction_n == big_n - 1,
        })
    for m_chain in group_chains(rows):
        for previous, current in zip(m_chain, m_chain[1:]):
            if current["m"] != previous["m"] + 1:
                continue
            strict = previous["N"] != previous["p"]
            if current["N"] < previous["N"] or (strict and current["N"] == previous["N"]):
                failures.append(f"p={current['p']} q={current['q']} m={current['m']}: N={current['N']} after N={previous['N']}")
    by_cell = {(row["p"], row["q"], row["m"]): row["N"] for row in rows}
    for (p, q, m), value in sorted(by_cell.items()):
        for (other_p, other_q, other_m), other in by_cell.items():
            if other_p == p and other_m == m and other_q > q and other > value:
                failures.append(f"p={p} m={m}: N={value} at q={q} but N={other} at larger q={other_q}")
    return failures, report


def group_chains(rows):
    chains = {}
    for row in rows:
        chains.setdefault((row["p"], row["q"]), []).append(row)
    return [sorted(chain, key=lambda row: row["m"]) for chain in chains.values()]


def main():
    parser = argparse.ArgumentParser()
    sub = parser.add_subparsers(dest="command", required=True)
    witness = sub.add_parser("witness")
    witness.add_argument("p", type=int)
    witness.add_argument("q", type=int)
    witness.add_argument("m", type=int)
    witness.add_argument("graph6")
    construction = sub.add_parser("construction")
    construction.add_argument("p", type=int)
    construction.add_argument("q", type=int)
    construction.add_argument("m", type=int)
    run = sub.add_parser("run")
    run.add_argument("out")
    run.add_argument("logs")
    args = parser.parse_args()
    if args.command == "witness":
        try:
            neighbours = parse_graph6(args.graph6)
        except ValueError as error:
            print(f"REJECT {error}")
            return 1
        reasons = check_witness(neighbours, args.p, args.q, args.m)
        if reasons:
            print("REJECT " + "; ".join(reasons))
            return 1
        structure = complement_structure(neighbours)
        print(f"ACCEPT n={len(neighbours)} complement={' + '.join(structure) if structure else 'other'}")
        return 0
    if args.command == "construction":
        total, description = best_construction(args.p, args.q, args.m)
        print(f"{total} {' + '.join(description)}")
        return 0
    failures, report = check_run(args.out, args.logs)
    with open(os.path.join(args.out, "structure.txt"), "w") as handle:
        for item in report:
            handle.write(
                f"{item['p']} {item['q']} {item['m']} {item['N']} "
                f"witness={item['witness_complement'].replace(' ', '')} "
                f"construction_n={item['construction_n']} "
                f"construction={item['construction'].replace(' ', '')} "
                f"construction_extremal={'yes' if item['construction_extremal'] else 'no'}\n"
            )
    for failure in failures:
        print(f"FAIL {failure}")
    print(f"checked {len(report)} rows, {len(failures)} failures")
    return 1 if failures else 0


if __name__ == "__main__":
    sys.exit(main())
