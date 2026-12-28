#!/usr/bin/env python3
import sys

order = int(sys.argv[1])
squares = {value * value % order for value in range(1, order)}
bits = [int((column - row) % order in squares) for column in range(order) for row in range(column)]
bits += [0] * (-len(bits) % 6)
groups = [bits[start:start + 6] for start in range(0, len(bits), 6)]
print(chr(63 + order) + "".join(chr(63 + int("".join(map(str, group)), 2)) for group in groups))
