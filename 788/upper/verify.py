import json
import sys


def largest_allowed_subset(n, blockers):
    forbidden = set(blockers)
    elements = range(n + 1, 2 * n)
    clash = {c: frozenset(b - c for b in forbidden if b - c != c and n < b - c < 2 * n) for c in elements}
    best = []

    def grow(open_elements, chosen):
        nonlocal best
        if len(chosen) > len(best):
            best = chosen
        matched, spare = set(), 0
        for c in open_elements:
            if c in matched:
                continue
            partner = next((d for d in clash[c] if d in open_elements and d not in matched and d != c), None)
            matched.add(c)
            matched.add(partner)
            spare += 1
        if len(chosen) + spare <= len(best):
            return
        pivot = min(open_elements, key=lambda c: len(clash[c] & open_elements))
        remaining = set(open_elements)
        for c in [pivot, *(clash[pivot] & open_elements)]:
            grow(frozenset(remaining - clash[c] - {c}), [*chosen, c])
            remaining.discard(c)

    grow(frozenset(elements), [])
    return best


def check(entry):
    n, blockers = entry["n"], entry["B"]
    if len(set(blockers)) != len(blockers) or min(blockers) <= 2 * n or max(blockers) >= 4 * n:
        return f"n={n} B out of range"
    subset = largest_allowed_subset(n, blockers)
    if any(a + b in set(blockers) for a in subset for b in subset if a < b):
        return f"n={n} inconsistent subset"
    total = len(blockers) + len(subset)
    matches = total == entry["value"] and len(subset) == entry["largest_C"]
    verdict = "OK" if matches else "FAILED"
    return f"n={n} |B|={len(blockers)} max|C|={len(subset)} total={total} claimed={entry['value']} {verdict}"


results = [check(entry) for entry in json.load(open(sys.argv[1]))]
print("\n".join(results))
sys.exit(not all(line.endswith("OK") for line in results))
