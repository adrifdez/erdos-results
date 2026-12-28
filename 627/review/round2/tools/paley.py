n = 17
residues = {(x * x) % n for x in range(1, n)}
bits = [int((j - i) % n in residues) for j in range(1, n) for i in range(j)]
bits += [0] * (-len(bits) % 6)
print(chr(63 + n) + "".join(chr(63 + int("".join(map(str, bits[k:k + 6])), 2)) for k in range(0, len(bits), 6)))
