import json
import os
import sys

sys.path.insert(0, os.path.dirname(os.path.abspath(__file__)))
import ladder

CONFIRM_STATE = os.path.join(ladder.OUT, "confirm.jsonl")


def main():
    threads = int(sys.argv[1])
    t_limit = int(sys.argv[2]) if len(sys.argv) > 2 else 10 ** 9
    done = set()
    if os.path.exists(CONFIRM_STATE):
        for line in open(CONFIRM_STATE):
            if line.strip():
                r = json.loads(line)
                done.add((r["t"], r["bound"]))
    values = [r for r in ladder.load_state() if r["kind"] == "value" and r["t"] <= t_limit]
    jobs = []
    for r in values:
        if "none" in r:
            jobs.append((r["t"], r["m"] - 1, "NONE"))
        jobs.append((r["t"], r["m"], "FOUND"))
    for t, bound, expected in jobs:
        if (t, bound) in done:
            continue
        result = ladder.run_pieces("second", t, bound, threads, True, "confirm")
        result["expected"] = expected
        result["agrees"] = result["verdict"] == expected
        with open(CONFIRM_STATE, "a") as handle:
            handle.write(json.dumps(result) + "\n")
        print(json.dumps(result), flush=True)


if __name__ == "__main__":
    main()
