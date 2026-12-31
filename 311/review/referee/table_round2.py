import re
import sys


def main():
    rows = []
    for n_value in range(233, 286):
        text_a = open(f"logs/claim2_{n_value}.log").read()
        survivors = re.findall(r"^  survivor \d+ D=(-?\d+)$", text_a, re.M)
        exact = re.search(r"stage1 exact candidates in window (\d+), after all residue filters (\d+)", text_a)
        bits = re.search(r"stage1 enumeration bits ([\d.]+) modulus bits ([\d.]+) window bits ([\d.]+)", text_a)
        verdict = re.search(r"^RESULT N=\d+ delta=\S+ (\S+) total time ([\d.]+)", text_a, re.M)
        witness = re.search(r"^witness check: .* equals D: (\d), distinct (\d), size (\d+)", text_a, re.M)
        minimum = re.search(r"^candidate D=(-?\d+) (\S+) feasible=1", text_a, re.M)
        below = sum(1 for line in re.findall(r"^candidate D=-?\d+ (\S+) feasible=\d", text_a, re.M) if line.startswith("|D|<"))
        text_b = ""
        for tag in ("exact2a", "exact2b", "exact2c", "exact2d"):
            try:
                candidate_text = open(f"logs/{tag}_{n_value}.log").read()
            except FileNotFoundError:
                continue
            if "STAGE1EXACT" in candidate_text:
                text_b = candidate_text
                break
        summary_b = re.search(r"^STAGE1EXACT N=\d+ below_claim=(\d+) at_claim=(\d+)", text_b, re.M)
        side = "S>1" if minimum and not minimum.group(1).startswith("-") else "S<1"
        rows.append(
            f"| {n_value} | {bits.group(1)} | {exact.group(1)} | {exact.group(2)} | {verdict.group(1)} ({side}) | "
            f"{'yes, ' + witness.group(3) + ' elements' if witness and witness.group(1) == '1' else 'NO'} | "
            f"{'below=' + summary_b.group(1) + ', at=' + summary_b.group(2) if summary_b else 'not run'} | {verdict.group(2)} s |")
    print("| N | A enumerated bits | A exact candidates in 2x window | A survivors of all filters | A minimum | A own witness | B (below claim, at claim) | A time |")
    print("|---|---|---|---|---|---|---|---|")
    print("\n".join(rows))


main()
