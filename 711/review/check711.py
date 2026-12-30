import sys
from math import gcd


def lcm_upto(n):
    L = 1
    for k in range(2, n + 1):
        L = L * k // gcd(L, k)
    return L


def window_multiples(n, t, a):
    return {k: [x for x in range(a, a + t) if x % k == 0] for k in range(1, n + 1)}


def max_matching(n, t, a):
    mult = window_multiples(n, t, a)
    owner = {}

    def try_assign(k, visited_pos, visited_mod):
        visited_mod.add(k)
        for x in mult[k]:
            if x in visited_pos:
                continue
            visited_pos.add(x)
            if x not in owner or try_assign(owner[x], visited_pos, visited_mod):
                owner[x] = k
                return True
        return False

    for k in range(n, 0, -1):
        visited_pos, visited_mod = set(), set()
        if not try_assign(k, visited_pos, visited_mod):
            return None, sorted(visited_mod)
    return {k: x for x, k in owner.items()}, None


def verify_sdr(n, t, a, sdr):
    if sorted(sdr) != list(range(1, n + 1)):
        return False
    xs = [sdr[k] for k in range(1, n + 1)]
    if len(set(xs)) != n:
        return False
    return all(a <= sdr[k] < a + t and sdr[k] % k == 0 for k in range(1, n + 1))


def obstacle_positions(n, t, a, S):
    return sorted({x for x in range(a, a + t) if any(x % k == 0 for k in S)})


def verify_obstacle(n, t, a, S):
    if not S or any(not (1 <= k <= n) for k in S) or len(set(S)) != len(S):
        return False
    return len(obstacle_positions(n, t, a, S)) < len(S)


def minimal_obstacle(n, t, a, S):
    S = list(S)
    changed = True
    while changed:
        changed = False
        for k in list(S):
            T = [m for m in S if m != k]
            if T and verify_obstacle(n, t, a, T):
                S = T
                changed = True
                break
    return sorted(S)


def decide(n, t, a):
    sdr, obst = max_matching(n, t, a)
    if sdr is not None:
        assert verify_sdr(n, t, a, sdr)
        return True, sdr
    assert verify_obstacle(n, t, a, obst)
    return False, minimal_obstacle(n, t, a, obst)


def brute_count(n, t):
    L = lcm_upto(n)
    return sum(1 for a in range(L) if not decide(n, t, a)[0])


def main():
    cmd = sys.argv[1]
    if cmd == "decide":
        n, t, a = map(int, sys.argv[2:5])
        good, cert = decide(n, t, a)
        if good:
            print(f"GOOD n={n} t={t} a={a} sdr=" + ",".join(f"{k}:{cert[k]}" for k in range(1, n + 1)))
        else:
            pos = obstacle_positions(n, t, a, cert)
            print(f"DEFICIENT n={n} t={t} a={a} S={cert} positions={pos} offsets={[x - a for x in pos]}")
    elif cmd == "brute":
        n, t = map(int, sys.argv[2:4])
        print(f"pybrute n={n} t={t} deficient={brute_count(n, t)}")
    elif cmd == "selftest":
        sdr, _ = max_matching(5, 9, 1)
        assert verify_sdr(5, 9, 1, sdr)
        bad = dict(sdr)
        bad[5] = sdr[5] + 1
        bad2 = dict(sdr)
        bad2[3] = bad2[1] if bad2[1] % 3 == 0 else bad2[3]
        bad2[1] = bad2[3]
        bad3 = dict(sdr)
        bad3[1] = 1 + 9
        print("reject_non_system_divisibility", not verify_sdr(5, 9, 1, bad))
        print("reject_non_system_duplicate", not verify_sdr(5, 9, 1, bad2))
        print("reject_non_system_outside", not verify_sdr(5, 9, 1, bad3))
        print("reject_non_obstacle", not verify_obstacle(29, 68, 3298730, [23, 24, 25, 26, 28]))
        print("reject_non_obstacle_full", not verify_obstacle(29, 69, 3298730, [23, 24, 25, 26, 27, 29]))
        print("accept_obstacle", verify_obstacle(29, 68, 3298730, [23, 24, 25, 26, 27, 29]))
    else:
        print("unknown command")


if __name__ == "__main__":
    main()
