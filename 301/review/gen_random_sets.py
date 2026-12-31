import random
import sys

n = int(sys.argv[1])
count = int(sys.argv[2])
mode = sys.argv[3]
seed = int(sys.argv[4])
rng = random.Random(seed)
if mode == 'small':
    active = sorted({int(t) for line in open(sys.argv[5]) for t in line.split()})
    for _ in range(count):
        print(' '.join(map(str, sorted(rng.sample(active, rng.randint(18, 24))))))
else:
    witness = [int(t) for t in open(sys.argv[5]).read().split()]
    others = [x for x in range(1, n + 1) if x not in set(witness)]
    for _ in range(count):
        base = set(rng.sample(witness, len(witness) - rng.randint(0, 12)))
        base |= set(rng.sample(others, rng.randint(0, 3)))
        print(' '.join(map(str, sorted(base))))
