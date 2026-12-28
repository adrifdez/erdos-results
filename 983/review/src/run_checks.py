import os
import signal
import subprocess
import sys
import time


def main():
    list_path, log_path, budget = sys.argv[1], sys.argv[2], float(sys.argv[3])
    deadline = time.time() + budget
    done = set()
    if os.path.exists(log_path):
        with open(log_path) as handle:
            for line in handle:
                parts = line.split()
                if len(parts) > 1 and parts[0] in ("PASS", "FAIL"):
                    done.add(parts[1])
    with open(list_path) as handle:
        claims = [line.strip() for line in handle if line.strip()]
    drat_trim = os.environ.get("DRAT_TRIM", "drat-trim")
    workdir = f"work_check_{os.getpid()}"
    for claim in claims:
        if claim in done:
            continue
        left = deadline - time.time()
        if left < 20:
            print(f"budget exhausted before {claim}", flush=True)
            return
        start = time.time()
        process = subprocess.Popen(["python3", "-I", "check983.py", "--workdir", workdir, "--drat-trim", drat_trim, "--timeout", str(int(left)), claim], stdout=subprocess.PIPE, stderr=subprocess.STDOUT, text=True, start_new_session=True)
        try:
            output, _ = process.communicate(timeout=left)
        except subprocess.TimeoutExpired:
            os.killpg(process.pid, signal.SIGKILL)
            process.communicate()
            print(f"budget exhausted during {claim}", flush=True)
            subprocess.run(["rm", "-rf", workdir])
            return
        with open(log_path, "a") as handle:
            for line in output.splitlines():
                if line.startswith(("PASS", "FAIL")):
                    handle.write(line + f" seconds={time.time() - start:.1f}\n")
    subprocess.run(["rm", "-rf", workdir])
    print("all claims done", flush=True)


if __name__ == "__main__":
    main()
