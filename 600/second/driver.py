import json
import os
import sys
import time
from concurrent.futures import ProcessPoolExecutor, as_completed

from solve_case import result_path, solve


def read_cases(path):
    with open(path) as handle:
        return [line.strip() for line in handle if line.strip()]


def main():
    n, k = int(sys.argv[1]), int(sys.argv[2])
    run_dir = sys.argv[3]
    workers = int(sys.argv[4])
    options = {
        "mutant": os.environ.get("MUTANT") or None,
        "solver_limit": os.environ.get("SOLVER_LIMIT"),
    }
    stop_at_sat = os.environ.get("STOP_AT_SAT") == "1"
    out_dir = os.path.join(run_dir, "results")
    work_dir = os.path.join(run_dir, "work")
    cases = read_cases(os.path.join(run_dir, "cases.txt"))
    pending = [c for c in cases if not os.path.exists(result_path(out_dir, c))]
    print(f"{time.strftime('%Y-%m-%d %H:%M:%S')} cases {len(cases)} pending {len(pending)} workers {workers}", flush=True)
    done = 0
    with ProcessPoolExecutor(max_workers=workers) as pool, open(os.path.join(run_dir, "log.jsonl"), "a") as log:
        futures = {pool.submit(solve, n, k, c, out_dir, work_dir, options): c for c in pending}
        for future in as_completed(futures):
            record = future.result()
            log.write(json.dumps(record) + "\n")
            log.flush()
            done += 1
            if done % 100 == 0 or record["status"] != "UNSAT":
                print(f"{time.strftime('%Y-%m-%d %H:%M:%S')} done {done}/{len(pending)} last {record['case']} {record['status']}", flush=True)
            if stop_at_sat and record["status"] == "SAT" and record["verified"]:
                for other in futures:
                    other.cancel()
                break
    print(f"{time.strftime('%Y-%m-%d %H:%M:%S')} driver finished", flush=True)


if __name__ == "__main__":
    main()
