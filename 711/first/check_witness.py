#!/usr/bin/env python3
import argparse
import math
import sys


def lcm_up_to(n):
    value = 1
    for k in range(2, n + 1):
        value = value * k // math.gcd(value, k)
    return value


def window_multiples(k, t, a):
    first = a + (-a) % k
    return list(range(first, a + t, k))


def obstacle_positions(n, t, a, moduli):
    positions = set()
    for k in moduli:
        positions.update(window_multiples(k, t, a))
    return positions


def is_obstacle(n, t, a, moduli):
    chosen = set(moduli)
    if not chosen or len(chosen) != len(moduli):
        return False
    if any(k < 1 or k > n for k in chosen):
        return False
    return len(obstacle_positions(n, t, a, chosen)) < len(chosen)


def is_system(n, t, a, representatives):
    if len(representatives) != n:
        return False
    if len(set(representatives)) != n:
        return False
    for k, x in enumerate(representatives, start=1):
        if not (a <= x < a + t) or x % k != 0:
            return False
    return True


def find_system(n, t, a):
    options = {k: window_multiples(k, t, a) for k in range(1, n + 1)}
    holder = {}

    def place(k, visited):
        for x in options[k]:
            if x in visited:
                continue
            visited.add(x)
            if x not in holder or place(holder[x], visited):
                holder[x] = k
                return True
        return False

    for k in range(1, n + 1):
        if not place(k, set()):
            return None
    by_modulus = {k: x for x, k in holder.items()}
    return [by_modulus[k] for k in range(1, n + 1)]


def least_good_length(n, a):
    t = n
    while find_system(n, t, a) is None:
        t += 1
    return t


def brute_table(n):
    period = lcm_up_to(n)
    least = [least_good_length(n, a) for a in range(period)]
    top = max(least)
    big_m = top + 1
    at_m_minus_2 = [a for a in range(period) if least[a] > big_m - 2]
    at_m_minus_1 = [a for a in range(period) if least[a] > big_m - 1]
    return period, big_m, at_m_minus_2, at_m_minus_1


def parse_ints(text):
    if text == "-":
        return []
    return [int(x) for x in text.split(",")]


def command_obstacle(args):
    ok = is_obstacle(args.n, args.t, args.a, parse_ints(args.moduli))
    positions = sorted(x - args.a for x in obstacle_positions(args.n, args.t, args.a, parse_ints(args.moduli)))
    print(f"obstacle n={args.n} t={args.t} a={args.a} moduli={args.moduli} offsets={positions} "
          f"{'CONFIRMED' if ok else 'REJECTED'}")
    return 0 if ok else 1


def command_system(args):
    ok = is_system(args.n, args.t, args.a, parse_ints(args.representatives))
    print(f"system n={args.n} t={args.t} a={args.a} {'CONFIRMED' if ok else 'REJECTED'}")
    return 0 if ok else 1


def command_brute(args):
    for n in range(args.low, args.high + 1):
        period, big_m, deficient_m2, deficient_m1 = brute_table(n)
        print(f"brute n {n} period {period} M {big_m} t {big_m - 2} count {len(deficient_m2)} "
              f"t {big_m - 1} count {len(deficient_m1)}")
        if args.lists:
            print(f"list n {n} t {big_m - 2} " + (",".join(map(str, deficient_m2)) or "-"))
        sys.stdout.flush()
    return 0


def command_extend(args):
    failures = 0
    windows = 0
    checked = 0
    summary = {}
    least_good = []
    header_seen = False
    with open(args.path) as handle:
        for line in handle:
            parts = line.split()
            if not parts:
                continue
            if parts[0] == "n":
                header_seen = True
                if int(parts[1]) != args.n or int(parts[3]) != args.t0:
                    print("header does not match n or t0")
                    return 1
                continue
            if parts[0] == "count":
                summary[int(parts[2])] = int(parts[3])
                continue
            if parts[0] != "a":
                continue
            fields = dict(zip(parts[0::2], parts[1::2]))
            a = int(fields["a"])
            good_length = int(fields["least_good"])
            last = int(fields["last_deficient"])
            windows += 1
            least_good.append(good_length)
            if (windows - 1) % args.every != 0 and last != args.largest:
                continue
            checked += 1
            checks = [
                last == good_length - 1,
                good_length > args.t0,
                is_obstacle(args.n, args.t0, a, parse_ints(fields["obstacle_t0"])),
                is_obstacle(args.n, last, a, parse_ints(fields["obstacle_last"])),
                is_system(args.n, good_length, a, parse_ints(fields["system"])),
            ]
            if args.minimal:
                chosen = parse_ints(fields["obstacle_last"])
                checks.append(all(not is_obstacle(args.n, last, a, [k for k in chosen if k != drop])
                                  for drop in chosen))
            if not all(checks):
                failures += 1
                print(f"FAILED a={a} checks={checks}")
    if not header_seen:
        print("no header")
        return 1
    for length, count in sorted(summary.items()):
        recount = sum(1 for g in least_good if g > length)
        if recount != count:
            failures += 1
            print(f"FAILED summary t={length} file={count} recount={recount}")
    largest = max(least_good) - 1 if least_good else args.t0 - 1
    at_largest = sum(1 for g in least_good if g - 1 == largest)
    print(f"extend-check n={args.n} t0={args.t0} windows={windows} checked={checked} largest_deficient={largest} "
          f"windows_at_largest={at_largest} failures={failures}")
    return 0 if failures == 0 else 1


def main():
    parser = argparse.ArgumentParser()
    sub = parser.add_subparsers(dest="command", required=True)
    p = sub.add_parser("obstacle")
    p.add_argument("n", type=int)
    p.add_argument("t", type=int)
    p.add_argument("a", type=int)
    p.add_argument("moduli")
    p.set_defaults(handler=command_obstacle)
    p = sub.add_parser("system")
    p.add_argument("n", type=int)
    p.add_argument("t", type=int)
    p.add_argument("a", type=int)
    p.add_argument("representatives")
    p.set_defaults(handler=command_system)
    p = sub.add_parser("brute")
    p.add_argument("low", type=int)
    p.add_argument("high", type=int)
    p.add_argument("--lists", action="store_true")
    p.set_defaults(handler=command_brute)
    p = sub.add_parser("extend")
    p.add_argument("n", type=int)
    p.add_argument("t0", type=int)
    p.add_argument("path")
    p.add_argument("--minimal", action="store_true")
    p.add_argument("--every", type=int, default=1)
    p.add_argument("--largest", type=int, default=-1)
    p.set_defaults(handler=command_extend)
    args = parser.parse_args()
    sys.exit(args.handler(args))


if __name__ == "__main__":
    main()
