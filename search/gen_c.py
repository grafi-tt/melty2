# SPDX-License-Identifier: Apache-2.0
"""Print the C source of a structure as a counter-based generator.

The function melty2_NAME(k, ctr) injects the counter into the key k[0..5] as arx.hpp (v0 = k0 ^ lo,
v1 = k1 + hi, v2 = k2 ^ hi, v3 = k3 + lo), applies the ops of the structure, and returns the word written
by the last op. The comment at the top gives the structure in the notation of the search, and every
statement the op it comes from. Key words that the structure never reads are left out (e.g. k[5] of a
160bit key).
"""
import argparse
import dataclasses
import enum
import textwrap

WIDTH = 110  # the width of the lines of the comment at the top
NUM_WORDS = 6


class Kind(enum.Enum):
    """The kind of an op, valued by its letter in the notation of the search."""
    Add = "A"
    Sub = "S"
    Xor = "X"
    XorRot = "R"

    @property
    def noun(self) -> str:
        return {Kind.Add: "addition", Kind.Sub: "subtraction", Kind.Xor: "xor", Kind.XorRot: "xor-rotation"}[self]


@dataclasses.dataclass(frozen=True)
class Op:
    kind: Kind
    dst: int
    src: int
    rot: int | None = None  # the rotation amount of Kind.XorRot

    def notation(self) -> str:
        s = f"{self.kind.value}{self.dst} {self.src}"
        return s if self.rot is None else f"{s} {self.rot}"

    def statement(self) -> str:
        d, s = self.dst, self.src
        match self.kind:
            case Kind.Add:
                return f"v{d} += v{s};"
            case Kind.Sub:
                return f"v{d} -= v{s};"
            case Kind.Xor:
                return f"v{d} ^= v{s};"
            case Kind.XorRot:
                return f"v{d} = rotl32(v{d} ^ v{s}, {self.rot});"


def parse_op(text: str) -> Op:
    t = text.split()
    kind = Kind(t[0][0])
    if len(t) != (3 if kind is Kind.XorRot else 2):
        raise ValueError(f"bad op: {text!r}")
    return Op(kind, int(t[0][1:]), int(t[1]), int(t[2]) if kind is Kind.XorRot else None)


def parse_structure(structure: str) -> list[Op]:
    return [parse_op(t) for t in structure.split(";") if t.strip()]


def notation(ops: list[Op]) -> str:
    return ";".join(op.notation() for op in ops)


def count_kinds(ops: list[Op]) -> dict[Kind, int]:
    return {kind: sum(op.kind is kind for op in ops) for kind in Kind}


def used_words(ops: list[Op]) -> list[int]:
    """The words read or written: v0..v3 always (the counter injection), v4 and v5 if an op uses them."""
    used = {0, 1, 2, 3}
    for op in ops:
        used |= {op.dst, op.src}
    return sorted(w for w in used if w < NUM_WORDS)


def instructions(ops: list[Op], rotate: bool) -> int:
    """The instructions with the counter injection (4) and an instruction per op; a rotation takes 1 more
    instruction with a rotation instruction, 3 without."""
    return 4 + len(ops) + (1 if rotate else 3) * count_kinds(ops)[Kind.XorRot]


def summary(ops: list[Op]) -> str:
    counts = ", ".join(f"{n} {kind.noun}{'s' if n > 1 else ''}" for kind, n in count_kinds(ops).items() if n)
    words = len(used_words(ops))
    return (f"{len(ops)} steps ({counts}) on {words} 32bit words ({words * 32}bit key); "
            f"{instructions(ops, True)} instructions with the counter injection "
            f"({instructions(ops, False)} without a rotation instruction). "
            f"Returns the output for the key k and the counter ctr.")


def wrap(text: str) -> str:
    return "\n * ".join(textwrap.wrap(text, WIDTH))


def header(name: str, comment: str, ops: list[Op]) -> str:
    return f"""/* {wrap(f"{name}: {comment}")}
 *
 * {wrap(summary(ops))}
 *
 * Structure: {notation(ops)}
 */"""


def function(name: str, ops: list[Op]) -> str:
    words = used_words(ops)
    init = ["v0 = k[0] ^ lo", "v1 = k[1] + hi", "v2 = k[2] ^ hi", "v3 = k[3] + lo"]
    init += [f"v{w} = k[{w}]" for w in words if w >= 4]
    body = "\n".join(f"    {op.statement():<30}/* {i:2d}: {op.notation()} */" for i, op in enumerate(ops, 1))
    return f"""uint32_t melty2_{name}(const uint32_t k[{len(words)}], uint64_t ctr) {{
    const uint32_t lo = (uint32_t)ctr, hi = (uint32_t)(ctr >> 32);
    uint32_t {", ".join(init)};

{body}
    return v{ops[-1].dst};
}}"""


def source(name: str, comment: str, ops: list[Op]) -> str:
    return f"""{header(name, comment, ops)}
#include <stdint.h>

static inline uint32_t rotl32(uint32_t x, int r) {{ return x << r | x >> (32 - r); }}

{function(name, ops)}"""


def main():
    parser = argparse.ArgumentParser(description=__doc__, formatter_class=argparse.RawDescriptionHelpFormatter)
    parser.add_argument("name", help="the name of the structure (the function is melty2_NAME)")
    parser.add_argument("structure", help='ops separated by ";", e.g. "R1 0 5;A2 1;..."')
    parser.add_argument("comment", help="the description at the top, e.g. where the structure comes from")
    args = parser.parse_args()
    print(source(args.name, args.comment, parse_structure(args.structure)))


if __name__ == "__main__":
    main()
