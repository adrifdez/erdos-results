import argparse
from math import comb


def degree_exclusion(n, k, min_edges, max_degree):
    if n * max_degree < 2 * min_edges:
        return f"L1: n*D = {n * max_degree} < 2E = {2 * min_edges}"
    neighbour_cap = min(max_degree, n + k - max_degree)
    other_cap = min(max_degree, n - 2)
    bound = max_degree + max_degree * neighbour_cap + (n - 1 - max_degree) * other_cap
    if bound < 2 * min_edges:
        return f"L2: degree sum <= {max_degree} + {max_degree}*{neighbour_cap} + {n - 1 - max_degree}*{other_cap} = {bound} < 2E = {2 * min_edges}"
    return None


def inner_exclusion(k, max_degree, inner_edges):
    low = (max_degree + 1) // 2
    high = (min(k, max_degree - 1) * max_degree) // 2
    if inner_edges < low:
        return f"L3: m = {inner_edges} < ceil(D/2) = {low}"
    if inner_edges > high:
        return f"L3: m = {inner_edges} > floor(min(k, D-1)*D/2) = {high}"
    return None


def enumerate_cases(n, k, min_edges, use_lemmas=True, split_inner_up_to=None, split_outer_up_to=0):
    cases, excluded = [], []
    allowed = [d for d in range(1, n) if not (use_lemmas and degree_exclusion(n, k, min_edges, d))]
    if split_inner_up_to is None:
        split_inner_up_to = min(allowed, default=0)
    for max_degree in range(1, n):
        reason = degree_exclusion(n, k, min_edges, max_degree)
        if reason and use_lemmas:
            excluded.append((max_degree, None, reason))
            continue
        inner_values = ["-"]
        if max_degree <= split_inner_up_to:
            inner_values = []
            for inner_edges in range(comb(max_degree, 2) + 1):
                inner_reason = inner_exclusion(k, max_degree, inner_edges)
                if inner_reason and use_lemmas:
                    excluded.append((max_degree, inner_edges, inner_reason))
                else:
                    inner_values.append(inner_edges)
        outer_values = range(comb(n - 1 - max_degree, 2) + 1) if max_degree <= split_outer_up_to else ["-"]
        cases.extend((max_degree, inner, outer) for inner in inner_values for outer in outer_values)
    return cases, excluded


def main():
    parser = argparse.ArgumentParser()
    parser.add_argument("n", type=int)
    parser.add_argument("k", type=int)
    parser.add_argument("min_edges", type=int)
    parser.add_argument("--cases-file", required=True)
    parser.add_argument("--excluded-file", required=True)
    parser.add_argument("--no-lemmas", action="store_true")
    parser.add_argument("--split-inner-up-to", type=int)
    parser.add_argument("--split-outer-up-to", type=int, default=0)
    args = parser.parse_args()
    if args.min_edges < 1:
        raise SystemExit("min_edges must be at least 1")
    cases, excluded = enumerate_cases(args.n, args.k, args.min_edges, not args.no_lemmas, args.split_inner_up_to, args.split_outer_up_to)
    with open(args.cases_file, "w") as handle:
        for max_degree, inner_edges, outer_edges in cases:
            handle.write(f"{args.n} {args.k} {args.min_edges} {max_degree} {inner_edges} {outer_edges}\n")
    with open(args.excluded_file, "w") as handle:
        for max_degree, inner_edges, reason in excluded:
            label = f"D={max_degree}" if inner_edges is None else f"D={max_degree} m={inner_edges}"
            handle.write(f"{label}: {reason}\n")
    print(f"{len(cases)} cases, {len(excluded)} excluded by lemmas")


if __name__ == "__main__":
    main()
