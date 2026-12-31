import sys
from fractions import Fraction

import brute1191
import parts

PUBLISHED = {
    **{mark_count: "1/1" for mark_count in range(1, 13)},
    21: "147/128", 22: "147/128", 23: "94/81", 24: "341/288", 25: "695/576", 26: "206/169", 27: "149/121",
    28: "61/49", 29: "495/392", 30: "185/144", 31: "1013/784", 32: "885/676",
    33: "1112/841", 34: "1201/900",
}

COMPUTED_HERE = {
    13: "145/144", 14: "65/64", 15: "51/49", 16: "53/50", 17: "52/49", 18: "119/108", 19: "10/9", 20: "451/400",
}


def check(mark_count, bound_text, part_total, prefix_depth, log_directory):
    bound = brute1191.parse_fraction(bound_text)
    strict = parts.run_parts(mark_count, bound_text, "strict", part_total, prefix_depth, log_directory=log_directory)
    loose = parts.run_parts(mark_count, bound_text, "nonstrict", part_total, prefix_depth, log_directory=log_directory)
    witness_ok = False
    witness = "-"
    for ruler_text in loose["rulers"]:
        ruler = [int(value) for value in ruler_text.split()]
        in_envelope = all(Fraction(ruler[k], k * k) <= bound for k in range(1, len(ruler)))
        witness_ok = (len(ruler) == mark_count + 1 and ruler[0] == 0 and brute1191.is_golomb(ruler)
                      and in_envelope and brute1191.profile(ruler) == bound)
        witness = ruler_text
        if not witness_ok:
            break
    passed = strict["verdict"] == "NONE" and loose["verdict"] == "FOUND" and witness_ok
    seconds = strict["part_seconds"]
    print(f"CHECK n={mark_count} rho={bound_text} {'PASS' if passed else 'FAIL'} strict={strict['verdict']} "
          f"strict_nodes={strict['nodes']} strict_wall={strict['wall_seconds']:.1f} strict_cpu={sum(seconds):.1f} "
          f"part_max={max(seconds):.1f} nonstrict={loose['verdict']} nonstrict_wall={loose['wall_seconds']:.1f} "
          f"witness_ok={witness_ok} witness={witness}", flush=True)
    return passed


def main():
    first_count = int(sys.argv[1])
    last_count = int(sys.argv[2])
    part_total = int(sys.argv[3]) if len(sys.argv) > 3 else 8
    prefix_depth = int(sys.argv[4]) if len(sys.argv) > 4 else 8
    log_directory = sys.argv[5] if len(sys.argv) > 5 else None
    values = {**COMPUTED_HERE, **PUBLISHED}
    results = [check(mark_count, values[mark_count], part_total, prefix_depth, log_directory)
               for mark_count in range(first_count, last_count + 1)]
    print(f"SUMMARY checked={len(results)} all_pass={all(results)}")


if __name__ == "__main__":
    main()
