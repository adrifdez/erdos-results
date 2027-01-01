#!/usr/bin/env python3
import math
import os
import sys


def is_square(x):
    if x < 0:
        return False
    s = math.isqrt(x)
    return s * s == x


def covers(k, n_max, elements):
    if len(elements) > k or len(set(elements)) != len(elements):
        return False
    if any(d < 0 or d > n_max for d in elements):
        return False
    return all(any(is_square(n - d) for d in elements) for n in range(n_max + 1))


def shift_bits(d, n_max):
    bits = 0
    m = 0
    while d + m * m <= n_max:
        bits |= 1 << (d + m * m)
        m += 1
    return bits


def expected_pieces(k, n_max, depth):
    limit = min(depth, k)
    everything = (1 << (n_max + 1)) - 1
    masks = [shift_bits(d, n_max) for d in range(n_max + 1)]
    pieces = []
    internal = 0
    level = [everything]
    for current in range(limit):
        seen = set()
        following = []
        for missing in level:
            if missing == 0:
                pieces.append((current, missing))
                continue
            internal += 1
            u = (missing & -missing).bit_length() - 1
            for m in range(math.isqrt(u), -1, -1):
                child = missing & ~masks[u - m * m]
                if child not in seen:
                    seen.add(child)
                    following.append(child)
        level = following
    pieces.extend((limit, missing) for missing in level)
    return pieces, internal


def state_hex(missing, n_max):
    return format(missing, "0{}x".format((n_max + 4) // 4))


def piece_name(piece, n_max):
    depth, missing = piece
    return "p_{}_{}.res".format(depth, state_hex(missing, n_max))


def parse_piece(filename):
    fields = {}
    with open(filename) as handle:
        for line in handle:
            parts = line.split()
            if not parts:
                continue
            fields[parts[0]] = parts[1] if len(parts) > 1 else ""
    return fields


def main():
    if len(sys.argv) != 5:
        print("usage: summary.py outdir k N depth")
        sys.exit(1)
    outdir = sys.argv[1]
    k = int(sys.argv[2])
    n_max = int(sys.argv[3])
    depth = int(sys.argv[4])
    pieces, internal = expected_pieces(k, n_max, depth)
    names = {piece_name(p, n_max): p for p in pieces}
    present = set()
    if os.path.isdir(outdir):
        present = {f for f in os.listdir(outdir) if f.endswith(".res")}
    extra = sorted(present - set(names))
    total_nodes = internal
    missing = 0
    bad = 0
    cover = None
    for name, (piece_depth, state) in names.items():
        full = os.path.join(outdir, name)
        if name not in present:
            missing += 1
            continue
        fields = parse_piece(full)
        ok = (
            "end" in fields
            and fields.get("k") == str(k)
            and fields.get("M") == str(n_max)
            and fields.get("depth") == str(piece_depth)
            and fields.get("state") == state_hex(state, n_max)
            and fields.get("result") in ("INFEASIBLE", "COVERS")
            and fields.get("nodes", "").isdigit()
        )
        if not ok:
            bad += 1
            print(f"BAD piece file {name}")
            continue
        total_nodes += int(fields["nodes"])
        if fields["result"] == "COVERS":
            elements = [int(x) for x in fields.get("set", "").split(",") if x != ""]
            if covers(k, n_max, elements):
                if cover is None:
                    cover = sorted(elements)
            else:
                bad += 1
                print(f"BAD cover in {name}")
    print(f"pieces expected={len(pieces)} present={len(pieces) - missing} missing={missing} bad={bad} extra={len(extra)} internal={internal}")
    for name in extra[:10]:
        print(f"EXTRA piece file {name}")
    if cover is not None:
        print(f"RESULT k={k} N={n_max} COVERS {','.join(map(str, cover))}")
    elif missing == 0 and bad == 0 and not extra:
        print(f"RESULT k={k} N={n_max} INFEASIBLE nodes={total_nodes}")
    else:
        print(f"RESULT k={k} N={n_max} INCOMPLETE")


if __name__ == "__main__":
    main()
