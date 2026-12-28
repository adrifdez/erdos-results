import json
import re
import subprocess
import sys
from pathlib import Path


def solve(independence, vertices, budget, lemmas, output):
    arguments = [f"{length}:{minimum}" for length, minimum in lemmas]
    command = ["./cegar", str(independence), str(vertices), str(budget), str(output), *arguments]
    answer = subprocess.run(command, capture_output=True, text=True).stdout.strip()
    print(answer, flush=True)
    return answer


def build(independence, limit, last_vertices, folder):
    folder.mkdir(parents=True, exist_ok=True)
    lemmas, witnesses, budget = [], {}, 0
    for vertices in range(independence + 1, last_vertices + 1):
        while True:
            if independence + budget > limit:
                return lemmas, witnesses
            usable = [lemma for lemma in lemmas if lemma[0] < vertices]
            output = folder / f"N{vertices}_k{budget}.sets"
            answer = solve(independence, vertices, budget, usable, output)
            if answer.startswith("SAT"):
                witnesses[vertices] = [int(x) for x in re.search(r"T=(.*)", answer)[1].split(",") if x]
                break
            if not answer.startswith("UNSAT"):
                raise RuntimeError(f"no answer for {independence} {vertices} {budget}")
            lemmas = [lemma for lemma in lemmas if lemma[0] != vertices] + [(vertices, budget + 1)]
            budget += 1
    return lemmas, witnesses


independence, limit, last_vertices = map(int, sys.argv[1:4])
root = Path(sys.argv[4])
lemmas, witnesses = build(independence, limit, last_vertices, root / f"s{independence}")
(root / f"s{independence}.json").write_text(json.dumps({"s": independence, "limit": limit, "lemmas": lemmas, "witnesses": witnesses}))
