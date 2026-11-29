# SPDX-License-Identifier: Apache-2.0
"""Print the C source of a structure as a counter-based generator.

The function melty2_NAME(k, ctr) injects the counter into the key k[0..5] as arx.hpp (v0 = k0 ^ lo,
v1 = k1 + hi, v2 = k2 ^ hi, v3 = k3 + lo), applies the ops of the structure, and returns the word written
by the last op. The comment at the top gives the structure in the notation of the search, and every
statement the op it comes from. Key words that the structure never reads are left out (e.g. k[5] of a
160bit key).
"""
import argparse
import textwrap


def main():
    parser = argparse.ArgumentParser(description=__doc__, formatter_class=argparse.RawDescriptionHelpFormatter)
    parser.add_argument("name", help="the name of the structure (the function is melty2_NAME)")
    parser.add_argument("structure", help='ops separated by ";", e.g. "R1 0 5;A2 1;..."')
    parser.add_argument("comment", help="the description at the top, e.g. where the structure comes from")
    args = parser.parse_args()

    ops = [t.split() for t in args.structure.split(";") if t.strip()]
    body = []
    used = {0, 1, 2, 3}
    for i, t in enumerate(ops, 1):
        c, d, s = t[0][0], int(t[0][1:]), int(t[1])
        used |= {d, s}
        stmt = {"A": f"v{d} += v{s};", "S": f"v{d} -= v{s};", "X": f"v{d} ^= v{s};",
                "R": f"v{d} = rotl32(v{d} ^ v{s}, {t[2] if c == 'R' else ''});"}[c]
        body.append(f"    {stmt:<30}/* {i:2d}: {' '.join(t)} */")
    kinds = {c: sum(t[0][0] == c for t in ops) for c in "ASXR"}
    names = {"A": "addition", "S": "subtraction", "X": "xor", "R": "xor-rotation"}
    counts = ", ".join(f"{n} {names[c]}{'s' if n > 1 else ''}" for c, n in kinds.items() if n)
    # the counter injection (4), an instruction per op, and a rotation (1 by a rotation instruction, 3 without)
    ins = 4 + len(ops) + kinds["R"]
    ins_norot = 4 + len(ops) + 3 * kinds["R"]
    words = len([w for w in used if w < 6])
    init = ["v0 = k[0] ^ lo", "v1 = k[1] + hi", "v2 = k[2] ^ hi", "v3 = k[3] + lo"]
    init += [f"v{w} = k[{w}]" for w in (4, 5) if w in used]
    head = "\n * ".join(textwrap.wrap(f"{args.name}: {args.comment}", 110))
    stat = "\n * ".join(textwrap.wrap(
        f"{len(ops)} steps ({counts}) on {words} 32bit words ({words * 32}bit key); {ins} instructions with the counter "
        f"injection ({ins_norot} without a rotation instruction). Returns the output for the key k and the counter ctr.",
        110))
    print(f"""/* {head}
 *
 * {stat}
 *
 * Structure: {";".join(" ".join(t) for t in ops)}
 */
#include <stdint.h>

static inline uint32_t rotl32(uint32_t x, int r) {{ return x << r | x >> (32 - r); }}

uint32_t melty2_{args.name}(const uint32_t k[{words}], uint64_t ctr) {{
    const uint32_t lo = (uint32_t)ctr, hi = (uint32_t)(ctr >> 32);
    uint32_t {", ".join(init)};

""" + "\n".join(body) + f"""
    return v{ops[-1][0][1:]};
}}""")


if __name__ == "__main__":
    main()
