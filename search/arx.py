# SPDX-License-Identifier: Apache-2.0
"""ARX structure on the 6x32bit melty2 state, as arx.hpp.

The counter (hi, lo) is injected as v0 ^= lo, v1 += hi, v2 ^= hi, v3 += lo, and then the ops run.
Op kinds: Add: v[d] += v[s];  Xor: v[d] ^= v[s];  Rot: v[d] = rotl(v[d] ^ v[s], r);  Sub: v[d] -= v[s].
Text form: "A d s", "X d s", "R d s r" and "S d s" separated by ';', e.g. "R1 0 5;A2 1;...".
The output of a prefix of m ops is the word written by op m - 1.
"""
import dataclasses
import enum
import os
import re

MAX_OPS = 48  # arx::kMaxOps
NUM_WORDS = 6
MASK32 = 0xffffffff
HPP = os.path.join(os.path.dirname(os.path.abspath(__file__)), "arx.hpp")


class Kind(enum.Enum):
    """The kind of an op (arx::OpType), valued by its letter in the text form."""
    Add = "A"
    Xor = "X"
    Rot = "R"
    Sub = "S"


@dataclasses.dataclass(frozen=True)
class Op:
    kind: Kind
    d: int
    s: int
    r: int = 0  # the rotation amount of Kind.Rot

    def additive(self) -> bool:
        return self.kind in (Kind.Add, Kind.Sub)

    def __str__(self) -> str:
        """The text form of the op, e.g. "R1 0 5" or "A2 1"."""
        t = f"{self.kind.value}{self.d} {self.s}"
        return f"{t} {self.r}" if self.kind is Kind.Rot else t


type Arx = list[Op]


@dataclasses.dataclass(frozen=True)
class Cost:
    """Instruction counts with (rot1) and without (rot3) a rotation instruction: 4 for the injection, 1 per op,
    and 1 (rotate) or 3 (two shifts and or) more per rotation; nrot rotations."""
    rot1: int
    rot3: int
    nrot: int


def cost(a: Arx) -> Cost:
    r = sum(o.kind is Kind.Rot for o in a)
    return Cost(4 + len(a) + r, 4 + len(a) + 3 * r, r)


def rotl(x: int, r: int) -> int:
    return (x << r | x >> (32 - r)) & MASK32 if r else x


def eval(a: Arx, m: int, k: list[int], ctr: int) -> int:
    """The output of the prefix of m ops for the key k and the counter ctr."""
    lo, hi = ctr & MASK32, ctr >> 32 & MASK32
    v = [k[0] ^ lo, (k[1] + hi) & MASK32, k[2] ^ hi, (k[3] + lo) & MASK32, k[4], k[5]]
    d = 0
    for o in a[:m]:
        d, s = o.d, v[o.s]
        match o.kind:
            case Kind.Add:
                v[d] = (v[d] + s) & MASK32
            case Kind.Xor:
                v[d] ^= s
            case Kind.Sub:
                v[d] = (v[d] - s) & MASK32
            case Kind.Rot:
                v[d] = rotl(v[d] ^ s, o.r)
    return v[d]


def repeated(a: Arx) -> bool:
    """arx::repeated: an addition, a subtraction or an xor of v[s] into v[d] is repeated without any write to
    v[d] or v[s] in between (A and S being of a kind), so that the ops merge into one op or cancel."""
    for j in range(1, len(a)):
        b = a[j]
        if b.kind is Kind.Rot:
            continue
        for o in reversed(a[:j]):
            if o.d == b.d:
                if o.additive() == b.additive() and o.kind is not Kind.Rot and o.s == b.s:
                    return True
                break  # v[d] is changed by another op
            if o.d == b.s:
                break  # v[s] is changed
    return False


def keys_propagated_by(a: Arx, k: int) -> bool:
    """arx::keys_propagated_by: every key word is read as a source operand (or a word depending on it is) by the
    first k ops."""
    dep = [1 << j for j in range(NUM_WORDS)]
    read = 0
    for o in a[:k]:
        read |= dep[o.s]
        dep[o.d] |= dep[o.s]
    return read == 63


def valid(a: Arx) -> bool:
    """arx::valid: every op affects the output, every key word reaches the output, and every key word passes
    through an addition or a subtraction before the output."""
    if not a:
        return False
    need = [False] * NUM_WORDS
    need[a[-1].d] = True
    for o in reversed(a):
        if not need[o.d]:
            return False
        need[o.s] = True
    if not all(need):
        return False
    # dep[w]: the initial words the value of w depends on; mixed[w]: those which have passed through an addition
    # or a subtraction
    dep = [1 << j for j in range(NUM_WORDS)]
    mixed = [0] * NUM_WORDS
    for o in a:
        nd = dep[o.d] | dep[o.s]
        nm = mixed[o.d] | mixed[o.s]
        if o.additive():
            nm |= nd
        dep[o.d], mixed[o.d] = nd, nm
    return mixed[a[-1].d] == 63


def parse(text: str) -> Arx:
    """Parse the text form as arx::parse; spaces (including newlines) around the ops are ignored. Raises
    ValueError for a malformed op, a word index out of 0..5, a rotation amount out of 0..31, or more than MAX_OPS
    ops."""
    def bad(what: str):
        raise ValueError(f"invalid structure ({what}): {text}")

    def number(field: str, hi: int) -> int:
        if not field.isascii() or not field.isdigit():
            bad("a number is expected")
        if int(field) > hi:
            bad("a number is out of range")
        return int(field)

    a = []
    for t in text.split(";"):
        if not t.strip():
            continue
        if len(a) == MAX_OPS:
            bad("too many ops")
        try:
            kind = Kind(t.lstrip()[0])
        except ValueError:
            bad("an op is A, X, R or S")
        f = t.lstrip()[1:].split()
        n = 3 if kind is Kind.Rot else 2
        if len(f) < n:
            bad("a number is expected")
        if len(f) > n:
            bad("ops are separated by ';'")
        a.append(Op(kind, number(f[0], NUM_WORDS - 1), number(f[1], NUM_WORDS - 1),
                    number(f[2], 31) if kind is Kind.Rot else 0))
    return a


def named(name: str) -> str:
    """The text form of the structure arx::NAME of arx.hpp (e.g. kMelty2). Raises KeyError if there is none."""
    with open(HPP) as f:
        m = re.search(r"\b" + re.escape(name) + r'\s*=\s*"([^"]*)"', f.read())
    if not m:
        raise KeyError(f"no {name} in {HPP}")
    return m.group(1)


def to_string(a: Arx) -> str:
    """The text form, the ops separated by ';' (e.g. "R1 0 5;A2 1"), as arx::to_string."""
    return ";".join(map(str, a))
