import ast
import random
import re

from witness_check import check_line


def main():
    random.seed(1)
    lines = [line for line in open("../witnesses.txt") if line.strip()]
    residue_trials = residue_rejected = 0
    bound_trials = bound_rejected = 0
    moduli_trials = moduli_rejected = 0
    for line in lines:
        residues = ast.literal_eval(re.search(r"residues=(\[[^\]]*\])", line).group(1))
        moduli = ast.literal_eval(re.search(r"moduli=(\[[^\]]*\])", line).group(1))
        for k in range(len(residues)):
            corrupted = list(residues)
            corrupted[k] = (corrupted[k] + 1 + random.randrange(moduli[k] - 1)) % moduli[k]
            residue_trials += 1
            residue_rejected += not check_line(line.replace(str(residues), str(corrupted)))["ok"]
        bound = int(re.search(r"ub=(\d+)", line).group(1))
        bound_trials += 1
        bound_rejected += not check_line(line.replace(f"ub={bound}", f"ub={bound - 1}"))["ok"]
        shrunk = list(moduli)
        shrunk[0] //= 2
        moduli_trials += 1
        moduli_rejected += not check_line(line.replace(str(moduli), str(shrunk)))["ok"]
    print(f"bound_minus_one: trials={bound_trials} rejected={bound_rejected} (all must be rejected)")
    print(f"wrong_modulus_of_2: trials={moduli_trials} rejected={moduli_rejected} (all must be rejected)")
    print(f"single_residue_changed: trials={residue_trials} rejected={residue_rejected} (informative only)")


if __name__ == "__main__":
    main()
