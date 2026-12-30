#!/usr/bin/env python3
import json
import sys


def main():
    rows = {}
    with open(sys.argv[1]) as handle:
        for line in handle:
            line = line.strip()
            if line:
                record = json.loads(line)
                rows[record["N"]] = record
    print("| N | mu(N) | exact | omitted | U0 (source) | sets checked | CPU s | wall s | threads |")
    print("|---:|---:|---|---|---|---:|---:|---:|---:|")
    for n in sorted(rows):
        r = rows[n]
        omitted = ", ".join(map(str, r.get("omitted", [])))
        print(
            f"| {n} | {r.get('mu_decimal', r.get('mu'))} | `{r.get('mu')}` | {omitted} | "
            f"{r['U0_decimal']} ({r['U0_source']}) | {r['sets_checked']} | {r['cpu_s']:.1f} | {r['wall_s']:.1f} | {r['threads']} |"
        )


if __name__ == "__main__":
    main()
