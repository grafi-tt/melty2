# SPDX-License-Identifier: Apache-2.0
"""Chained structures: a constrained form of the ARX structures, and the moves of an annealing keeping it.

Writing an op of destination j and source i as j <- i, a structure is chained if
  1. its ops alternate R and an additive op (A or S), from an R: R at the ops 1, 3, 5, ..., A or S at 2, 4, ...;
  2. every op after the first continues the previous one j <- i: it is either k <- j ("a link": the chain goes on
     from j) or j <- k ("a fold" of k into j), and it is a fold if and only if it is the last op using k (k appears in
     no later op, neither as a destination nor as a source); and the source of the first op is used again.
So the folds retire the words one by one: every word but the output is last used as the source of a fold, and the
last op is a fold into the output word (6 words: 5 folds, the last op one of them). The structures are fewer and
easier to read than the free ones, and a walk among them overfits the tests less.

  chain.py check STRUCTURE...           whether the structures are chained (the first violation, if not)
  chain.py near [--n N] [--ops L] STRUCTURE
                                        the N chained structures of L ops (default that of the structure) closest to
                                        it, by a beam search: an op scores 3 for the destination and the source of
                                        the structure's op at its position, 1 for either; a rotation is that of the
                                        structure's op if it is an R, else RANDOM_ROT; an additive op keeps A or S of
                                        the structure's op, else A. Only the valid structures (arx.valid, every key
                                        word read by DEADLINE ops, no op repeated) are printed, "SCORE<TAB>structure".

The moves of the annealing (sa_stat.py --chain) keep the kinds of the ops: a new rotation amount, A <-> S, a new
link or fold for 1 to 3 consecutive ops, or two words exchanged in the ops from one on (as a relabeling of the rest
of the chain); the last op is then recomputed as the fold of the one word left into the destination of the op before
it. A candidate is kept only if it is chained (and valid, as any candidate of sa_stat.py).
"""
import argparse
import dataclasses
import random
import sys

import arx
from arx import Arx, Kind, Op

RANDOM_ROT = 16  # the rotation amount of an R op of near at the position of another kind in the structure


def violation(a: Arx) -> str | None:
    """the first violation of the constraints of a chained structure, or None"""
    for t, o in enumerate(a):
        if (o.kind is Kind.Rot) != (t % 2 == 0) or o.kind is Kind.Xor:
            return f"op {t + 1} ({o}) is not an {'R' if t % 2 == 0 else 'A or S'}"
        if o.d == o.s:
            return f"op {t + 1} ({o}) reads its destination"
    last = {}  # the index of the last op using a word
    for t, o in enumerate(a):
        last[o.d] = last[o.s] = t
    if len(a) > 1 and last[a[0].s] == 0:
        return f"the source of op 1 ({a[0]}) is used once"
    for t in range(1, len(a)):
        p, o = a[t - 1], a[t]
        if o.s == p.d:
            fold = False
        elif o.d == p.d:
            fold = True
        else:
            return f"op {t + 1} ({o}) continues neither the destination of op {t} ({p})"
        if fold != (last[o.s] == t):
            return (f"op {t + 1} ({o}) is a fold of v{o.s}, used again" if fold else
                    f"op {t + 1} ({o}) is a link from v{o.s}, used last")
    return None


def chained(a: Arx) -> bool:
    return violation(a) is None


def fix_last(a: Arx) -> Arx | None:
    """the structure with its last op the fold of the one word left into the destination of the op before it (the
    words used by the ops before minus those retired by their folds), or None if not one word is left"""
    if len(a) < 2:
        return a
    retired = set()
    for t in range(1, len(a) - 1):
        if a[t].d == a[t - 1].d:
            retired.add(a[t].s)
    d = a[-2].d
    left = set(range(arx.NUM_WORDS)) - retired - {d}
    if len(left) != 1:
        return None
    return a[:-1] + [dataclasses.replace(a[-1], d=d, s=left.pop())]


def mutate(a: Arx, lo: int, hi: int, rnd: random.Random, sub: bool) -> Arx | None:
    """a move among the ops lo..hi-1 keeping their kinds, the last op recomputed (see above); None if it fails
    (the caller checks that the candidate is chained)"""
    c = list(a)
    k = rnd.random()
    if k < 0.35:
        rots = [t for t in range(lo, hi) if c[t].kind is Kind.Rot]
        if not rots:
            return None
        t = rnd.choice(rots)
        c[t] = dataclasses.replace(c[t], r=rnd.randrange(1, 32))
        return c
    if k < 0.5:
        adds = [t for t in range(lo, hi) if c[t].kind is not Kind.Rot]
        if not adds or not sub:
            return None
        t = rnd.choice(adds)
        c[t] = dataclasses.replace(c[t], kind=Kind.Sub if c[t].kind is Kind.Add else Kind.Add)
        return c
    top = min(hi, len(c) - 1)  # the last op is recomputed
    if top <= lo:
        return None
    t = rnd.randrange(lo, top)
    if k < 0.85:
        for u in range(t, min(top, t + rnd.randint(1, 3))):
            w = rnd.randrange(arx.NUM_WORDS)
            if u == 0:
                d, s = w, rnd.randrange(arx.NUM_WORDS)
            elif rnd.random() < 0.5:
                d, s = w, c[u - 1].d  # a link
            else:
                d, s = c[u - 1].d, w  # a fold
            c[u] = dataclasses.replace(c[u], d=d, s=s)
    else:
        x, y = rnd.sample(range(arx.NUM_WORDS), 2)
        swap = {x: y, y: x}
        for u in range(t, top):
            c[u] = dataclasses.replace(c[u], d=swap.get(c[u].d, c[u].d), s=swap.get(c[u].s, c[u].s))
    return fix_last(c)


def near(target: Arx, n_ops: int, n: int, width: int, deadline: int) -> list[tuple[int, Arx]]:
    """the n best chained structures of n_ops ops by the score of near (see above), by a beam search of width"""
    def op_at(t: int, d: int, s: int) -> Op:
        o = target[t] if t < len(target) else None
        if t % 2 == 0:
            return Op(Kind.Rot, d, s, o.r if o and o.kind is Kind.Rot else RANDOM_ROT)
        return Op(Kind.Sub if o and o.kind is Kind.Sub else Kind.Add, d, s)

    def gain(t: int, d: int, s: int) -> int:
        if t >= len(target):
            return 0
        o = target[t]
        return 3 if (o.d, o.s) == (d, s) else int(o.d == d) + int(o.s == s)

    words = range(arx.NUM_WORDS)
    # a state: (score, ops (as (d, s)), the retired words); the words not retired but the destination are to be
    # folded by the ops left, so at most so many, and none at the end (so a link reads a word used again)
    beam = [(gain(0, d, s), [(d, s)], frozenset()) for d in words for s in words if d != s]
    for t in range(1, n_ops):
        nxt = {}
        for sc, ops, ret in beam:
            j = ops[-1][0]
            for k in words:
                if k == j or k in ret:
                    continue
                for d, s, r in ((k, j, ret), (j, k, ret | {k})):
                    left = arx.NUM_WORDS - len(r) - 1  # the words to fold, but the output
                    if left > n_ops - 1 - t or (t == n_ops - 1 and left):
                        continue
                    c = (sc + gain(t, d, s), ops + [(d, s)], r)
                    key = tuple(c[1])
                    if key not in nxt or nxt[key][0] < c[0]:
                        nxt[key] = c
        beam = sorted(nxt.values(), key=lambda c: -c[0])[:width]
    out = []
    for sc, ops, _ in beam:
        a = [op_at(t, d, s) for t, (d, s) in enumerate(ops)]
        if chained(a) and arx.valid(a) and arx.keys_propagated_by(a, deadline) and not arx.repeated(a):
            out.append((sc, a))
            if len(out) == n:
                break
    return out


def main():
    ap = argparse.ArgumentParser(description=__doc__, formatter_class=argparse.RawDescriptionHelpFormatter)
    ap.add_argument("--n", type=int, default=5, help="near: the structures printed")
    ap.add_argument("--ops", type=int, help="near: the ops of the structures (default those of the structure)")
    ap.add_argument("--width", type=int, default=20000, help="near: the width of the beam")
    ap.add_argument("--deadline", type=int, default=12, help="near: every key word read by this op")
    ap.add_argument("cmd", choices=["check", "near"])
    ap.add_argument("structures", nargs="+")
    a = ap.parse_args()
    try:
        sts = [arx.parse(s) for s in a.structures]
    except ValueError as e:
        ap.error(str(e))
    if a.cmd == "check":
        bad = 0
        for s in sts:
            v = violation(s)
            print(f"{'chained' if v is None else v}\t{arx.to_string(s)}")
            bad += v is not None
        return 1 if bad else 0
    if len(sts) != 1:
        ap.error("near takes one structure")
    for sc, s in near(sts[0], a.ops or len(sts[0]), a.n, a.width, a.deadline):
        print(f"{sc}\t{arx.to_string(s)}")
    return 0


if __name__ == "__main__":
    sys.exit(main())
