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

import arx
from arx import Arx, Kind, Op

WIDTH = 110  # the width of the lines of the comment at the top

# the nouns of the kinds, in the order of the counts in the comment
NOUNS = {Kind.Add: "addition", Kind.Sub: "subtraction", Kind.Xor: "xor", Kind.Rot: "xor-rotation"}


def statement(o: Op) -> str:
    match o.kind:
        case Kind.Add:
            return f"v{o.d} += v{o.s};"
        case Kind.Sub:
            return f"v{o.d} -= v{o.s};"
        case Kind.Xor:
            return f"v{o.d} ^= v{o.s};"
        case Kind.Rot:
            return f"v{o.d} = rotl32(v{o.d} ^ v{o.s}, {o.r});"


def used_words(a: Arx) -> list[int]:
    """The words read or written: v0..v3 always (the counter injection), v4 and v5 if an op uses them."""
    return sorted({0, 1, 2, 3} | {o.d for o in a} | {o.s for o in a})


def summary(a: Arx) -> str:
    counts = ((NOUNS[kind], sum(o.kind is kind for o in a)) for kind in NOUNS)
    kinds = ", ".join(f"{n} {noun}{'s' if n > 1 else ''}" for noun, n in counts if n)
    words = len(used_words(a))
    c = arx.cost(a)
    return (f"{len(a)} steps ({kinds}) on {words} 32bit words ({words * 32}bit key); "
            f"{c.rot1} instructions with the counter injection ({c.rot3} without a rotation instruction). "
            f"Returns the output for the key k and the counter ctr.")


def wrap(text: str) -> str:
    return "\n * ".join(textwrap.wrap(text, WIDTH))


def header(name: str, comment: str, a: Arx) -> str:
    return f"""/* {wrap(f"{name}: {comment}")}
 *
 * {wrap(summary(a))}
 *
 * Structure: {arx.to_string(a)}
 */"""


def function(name: str, a: Arx) -> str:
    words = used_words(a)
    init = ["v0 = k[0] ^ lo", "v1 = k[1] + hi", "v2 = k[2] ^ hi", "v3 = k[3] + lo"]
    init += [f"v{w} = k[{w}]" for w in words if w >= 4]
    body = "\n".join(f"    {statement(o):<30}/* {i:2d}: {o} */" for i, o in enumerate(a, 1))
    return f"""uint32_t melty2_{name}(const uint32_t k[{len(words)}], uint64_t ctr) {{
    const uint32_t lo = (uint32_t)ctr, hi = (uint32_t)(ctr >> 32);
    uint32_t {", ".join(init)};

{body}
    return v{a[-1].d};
}}"""


def source(name: str, comment: str, a: Arx) -> str:
    return f"""{header(name, comment, a)}
#include <stdint.h>

static inline uint32_t rotl32(uint32_t x, int r) {{ return x << r | x >> (32 - r); }}

{function(name, a)}"""


def main():
    parser = argparse.ArgumentParser(description=__doc__, formatter_class=argparse.RawDescriptionHelpFormatter)
    parser.add_argument("name", help="the name of the structure (the function is melty2_NAME)")
    parser.add_argument("structure", help='ops separated by ";", e.g. "R1 0 5;A2 1;..."')
    parser.add_argument("comment", help="the description at the top, e.g. where the structure comes from")
    args = parser.parse_args()
    print(source(args.name, args.comment, arx.parse(args.structure)))


if __name__ == "__main__":
    main()
