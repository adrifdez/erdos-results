import argparse
import sys


def parse_blocks(paths):
    results = {}
    for path in paths:
        current = None
        with open(path) as handle:
            for raw in handle:
                parts = raw.split()
                if not parts:
                    continue
                key = parts[0]
                if key == "N":
                    current = {"N": int(parts[1]), "powerful": [], "source": path}
                    if current["N"] in results:
                        raise SystemExit(f"duplicate N={current['N']} in {path}")
                    results[current["N"]] = current
                elif current is None:
                    continue
                elif key == "powerful":
                    current["powerful"].append((int(parts[1]), parts[2]))
                elif key in ("C", "powerful_count", "P", "B"):
                    current[key] = int(parts[1])
    for block in results.values():
        if len(block["powerful"]) != block.get("powerful_count", -1):
            raise SystemExit(f"powerful_count mismatch for N={block['N']} in {block['source']}")
    return results


def compare_against(reference, candidate, label):
    failures = 0
    rows = []
    for n in sorted(reference):
        expected = reference[n]
        got = candidate.get(n)
        if got is None:
            rows.append(f"N={n:2d} missing in {label}")
            failures += 1
            continue
        same_c = expected["C"] == got["C"]
        same_hits = sorted(expected["powerful"]) == sorted(got["powerful"])
        same_p = expected.get("P") == got.get("P")
        status = "ok" if same_c and same_hits and same_p else "MISMATCH"
        if status != "ok":
            failures += 1
        rows.append(
            f"N={n:2d} P={got.get('P')} C_ref={expected['C']} C={got['C']} "
            f"hits_ref={len(expected['powerful'])} hits={len(got['powerful'])} {status}"
        )
    return failures, rows


def command_brute(args):
    reference = parse_blocks([args.reference])
    candidate = parse_blocks(args.runs)
    failures, rows = compare_against(reference, candidate, args.label)
    print("\n".join(rows))
    print(f"{'PASS' if failures == 0 else 'FAIL'} {args.label}: {len(reference) - failures}/{len(reference)} values of N agree")
    return failures


def command_same(args):
    split = args.runs.index("--")
    first = parse_blocks(args.runs[:split])
    second = parse_blocks(args.runs[split + 1 :])
    common = {n: first[n] for n in first if n in second}
    failures, rows = compare_against(common, second, args.label)
    print("\n".join(rows))
    print(f"{'PASS' if failures == 0 else 'FAIL'} {args.label}: {len(common) - failures}/{len(common)} values of N agree")
    return failures


def command_published(args):
    expected = []
    with open(args.reference) as handle:
        for raw in handle:
            parts = raw.split()
            if parts:
                expected.append((int(parts[0]), parts[1]))
    candidate = parse_blocks(args.runs)
    missing_n = [n for n in range(1, args.max_n + 1) if n not in candidate]
    found = sorted(hit for n in range(1, args.max_n + 1) if n in candidate for hit in candidate[n]["powerful"])
    expected = sorted(expected)
    extra = [hit for hit in found if hit not in expected]
    lost = [hit for hit in expected if hit not in found]
    for hit in extra:
        print(f"extra {hit[0]} {hit[1]}")
    for hit in lost:
        print(f"lost {hit[0]} {hit[1]}")
    if missing_n:
        print(f"missing N: {missing_n}")
    ok = not extra and not lost and not missing_n
    print(
        f"{'PASS' if ok else 'FAIL'} {args.label}: found {len(found)} powerful values for N<={args.max_n}, "
        f"published {len(expected)}, extra {len(extra)}, lost {len(lost)}"
    )
    return 0 if ok else 1


def main():
    parser = argparse.ArgumentParser()
    sub = parser.add_subparsers(dest="command", required=True)
    brute = sub.add_parser("brute")
    brute.add_argument("--label", required=True)
    brute.add_argument("reference")
    brute.add_argument("runs", nargs="+")
    same = sub.add_parser("same")
    same.add_argument("--label", required=True)
    same.add_argument("runs", nargs=argparse.REMAINDER)
    published = sub.add_parser("published")
    published.add_argument("--label", required=True)
    published.add_argument("--max-n", type=int, default=32)
    published.add_argument("reference")
    published.add_argument("runs", nargs="+")
    args = parser.parse_args()
    handlers = {"brute": command_brute, "same": command_same, "published": command_published}
    failures = handlers[args.command](args)
    sys.exit(1 if failures else 0)


if __name__ == "__main__":
    main()
