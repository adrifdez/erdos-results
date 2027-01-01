import math
import os
import subprocess
import sys
import time

sys.path.insert(0, os.path.dirname(os.path.abspath(__file__)))
import sat_cubes
import sat_driver


def main():
    moduli = [int(x) for x in sys.argv[1].split()]
    idx = int(sys.argv[2])
    workdir = sys.argv[3]
    k = int(sys.argv[4]) if len(sys.argv) > 4 else 5
    enc = sat_cubes.Encoder(moduli)
    enc.base([p for p, e in sat_cubes.factorize(enc.L).items() if e == 1])
    cm = sat_driver.default_cube_moduli(enc.moduli, k)
    cubes = sat_cubes.tree_cubes(enc.moduli, enc.L, cm)
    os.makedirs(workdir, exist_ok=True)
    path = os.path.join(workdir, f"cube{idx}.cnf")
    enc.write(path, sat_cubes.cube_units(enc, cubes[idx]))
    t0 = time.time()
    out = subprocess.run(["cadical", "-q", path], capture_output=True, text=True).stdout
    status, model = sat_driver.parse_output(out)
    secs = time.time() - t0
    extra = ""
    if status == "SATISFIABLE":
        true = set(l for l in model if l > 0)
        pairs = []
        for m in enc.moduli:
            chosen = [a for a in range(m) if enc.var[(m, a)] in true]
            pairs.append((m, chosen[0] if len(chosen) == 1 else -1))
        ok = all(a >= 0 for _, a in pairs) and sat_driver.verify_covering(pairs, enc.L)
        extra = f" verified={'yes' if ok else 'NO'} witness=" + " ".join(f"{m}:{a}" for m, a in pairs)
    os.remove(path)
    print(f"cube={idx} of {len(cubes)} cube_moduli={','.join(map(str, cm))} status={status} time={secs:.1f}s{extra} | {' '.join(map(str, moduli))}")


main()
