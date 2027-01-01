import hashlib
import os
import sys

import sat_cubes
import sat_driver

S = [3, 5, 6, 7, 9, 10, 14, 15, 16, 18, 20, 21, 24, 28, 30, 35, 36, 40, 42, 45, 48, 56, 60, 63, 70, 72, 80, 84]


def md5(path):
    return hashlib.md5(open(path, "rb").read()).hexdigest()


def main():
    removed = int(sys.argv[1])
    cnf_dir = sys.argv[2]
    moduli = [m for m in S if m != removed]
    enc = sat_cubes.Encoder(moduli)
    rgs = [p for p, e in sat_cubes.factorize(enc.L).items() if e == 1]
    enc.base(rgs, 0)
    cube_moduli = sat_driver.default_cube_moduli(enc.moduli, 5)
    cubes = sat_cubes.tree_cubes(enc.moduli, enc.L, cube_moduli, break_mode=0)
    scratch = os.path.join(cnf_dir, "regen_tmp.cnf")
    identical = 0
    for idx, cube in enumerate(cubes):
        enc.write(scratch, sat_cubes.cube_units(enc, cube))
        identical += md5(scratch) == md5(os.path.join(cnf_dir, f"cube{idx}.cnf"))
    os.remove(scratch)
    print(f"removed={removed} rgs={rgs} cube_moduli={cube_moduli} cubes={len(cubes)} identical={identical}")


if __name__ == "__main__":
    main()
