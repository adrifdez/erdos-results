import sys


def is_graphical_necessary(seq):
    ordered = sorted(seq, reverse=True)
    if sum(ordered) % 2:
        return False
    for r in range(1, len(ordered) + 1):
        head = sum(ordered[:r])
        tail = sum(min(d, r) for d in ordered[r:])
        if head > r * (r - 1) + tail:
            return False
    return True


def has_enough_partners(active_seq, active, k):
    for index, degree in enumerate(active_seq):
        cap = active + k - degree
        partners = sum(
            1 for other, d in enumerate(active_seq) if other != index and 2 <= d <= cap
        )
        if partners < degree:
            return False
    return True


def min_square_sum(total, slots):
    if slots == 0:
        return 0
    base, extra = divmod(total, slots)
    return extra * (base + 1) ** 2 + (slots - extra) * base * base


def active_sequences(active, k, degree_sum):
    square_cap_times_two = (active + k) * degree_sum
    results = []
    prefix = []

    def extend(slots_left, sum_left, square_sum, max_degree):
        if slots_left == 0:
            if sum_left == 0:
                results.append(tuple(prefix))
            return
        for degree in range(min(max_degree, sum_left - 2 * (slots_left - 1)), 1, -1):
            rest_sum = sum_left - degree
            rest_slots = slots_left - 1
            if rest_sum > degree * rest_slots:
                break
            rest_min_square = min_square_sum(rest_sum, rest_slots)
            if 2 * (square_sum + degree * degree + rest_min_square) > square_cap_times_two:
                continue
            prefix.append(degree)
            extend(rest_slots, rest_sum, square_sum + degree * degree, degree)
            prefix.pop()

    extend(active, degree_sum, 0, active - 1)
    return results


def candidate_sequences(n, k, min_edges):
    cases = []
    for isolated in range(n + 1):
        active = n - isolated
        if active < 3:
            continue
        max_edges = (active * (active + k)) // 4
        for edges in range(max(min_edges, 1), max_edges + 1):
            for active_seq in active_sequences(active, k, 2 * edges):
                if not has_enough_partners(active_seq, active, k):
                    continue
                if not is_graphical_necessary(active_seq):
                    continue
                cases.append(active_seq + (0,) * isolated)
    return cases


def case_name(seq):
    return "-".join(str(d) for d in seq)


def main():
    n, k, min_edges = (int(a) for a in sys.argv[1:4])
    for seq in candidate_sequences(n, k, min_edges):
        print(case_name(seq))


if __name__ == "__main__":
    main()
