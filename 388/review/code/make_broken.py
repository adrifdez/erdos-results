import os
import sys

VARIANTS = {
    "sieve1_zero": ("sieve1.c",
                    "ok[r] = sq[(v + 1) % p];",
                    "ok[r] = ((v + 1) % p) ? sq[(v + 1) % p] : 0;"),
    "sieve1_offset": ("sieve1.c",
                      "off[d] = ((t0 % p) + (r % p) * dinv[d]) % p;",
                      "off[d] = ((t0 % p) + (r % p) * dinv[d] + 1) % p;"),
    "sieve2_mask": ("sieve2.c",
                    "if (len % 64) seg[nw - 1] = (1ULL << (len % 64)) - 1;",
                    "if (len % 64) seg[nw - 1] = (1ULL << (len % 64 - 1)) - 1;"),
    "lloop1_floor": ("lloop1.c",
                     "u128 A = qlo + (rlo != 0);",
                     "u128 A = qlo;"),
    "lloop1_range": ("lloop1.c",
                     "uint64_t count = (lb - first) / mod + 1;",
                     "uint64_t count = (lb - first) / mod;"),
}


def main():
    src_dir = sys.argv[1]
    out_dir = sys.argv[2]
    os.makedirs(out_dir, exist_ok=True)
    for name, (src, old, new) in VARIANTS.items():
        text = open(os.path.join(src_dir, src)).read()
        assert text.count(old) == 1, name
        with open(os.path.join(out_dir, name + ".c"), "w") as fh:
            fh.write(text.replace(old, new))
        print("wrote", name)


if __name__ == "__main__":
    main()
