import random
import sys

random.seed(627)
lines = sys.stdin.read().split()
random.shuffle(lines)
for line in lines:
    order = ord(line[0]) - 63
    bits = [(ord(symbol) - 63) >> shift & 1 for symbol in line[1:] for shift in range(5, -1, -1)]
    pairs = [(low, high) for high in range(order) for low in range(high)]
    edges = {pair for pair, bit in zip(pairs, bits) if bit}
    image = random.sample(range(order), order)
    moved = {tuple(sorted((image[low], image[high]))) for low, high in edges}
    packed = [int(pair in moved) for pair in pairs]
    packed += [0] * (-len(packed) % 6)
    body = "".join(chr(63 + int("".join(map(str, packed[start:start + 6])), 2)) for start in range(0, len(packed), 6))
    print(line[0] + body)
