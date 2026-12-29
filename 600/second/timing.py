import json
import os
import sys


def main():
    run_dir = sys.argv[1]
    total_cases = int(sys.argv[2]) if len(sys.argv) > 2 else None
    workers = int(sys.argv[3]) if len(sys.argv) > 3 else 8
    results_dir = os.path.join(run_dir, "results")
    records = []
    for name in os.listdir(results_dir):
        if name.endswith(".json"):
            with open(os.path.join(results_dir, name)) as handle:
                records.append(json.loads(handle.read()))
    cpu = [r["encode_seconds"] + r["solve_seconds"] + r.get("check_seconds", 0) for r in records]
    mean = sum(cpu) / len(cpu)
    print(f"cases {len(records)} cpu total {sum(cpu):.1f}s mean {mean:.2f}s max {max(cpu):.1f}s")
    print(f"solve mean {sum(r['solve_seconds'] for r in records) / len(records):.2f}s drat-trim mean {sum(r.get('check_seconds', 0) for r in records) / len(records):.2f}s largest proof {max(r.get('proof_bytes', 0) for r in records) / 1e6:.1f} MB")
    for r in sorted(records, key=lambda r: -r["solve_seconds"])[:5]:
        print(f"  {r['case']} edges={r['edges']} {r['status']} solve={r['solve_seconds']}s check={r.get('check_seconds')}s")
    if total_cases:
        print(f"projected for {total_cases} cases on {workers} workers: {mean * total_cases / workers / 3600:.2f} h")


if __name__ == "__main__":
    main()
