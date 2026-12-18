# SPDX-License-Identifier: Apache-2.0
"""Simulated annealing of a structure against the statistical tests of testu01_stest.

The objective is the largest z-score of the tests of the stages of the file PLAN (a stage per line,
"M[,M...] tests scale keylist [offset]", as testu01_stest --plan: the tests at the steps M for the keys of
the list, in both counter orders; a key spec "keymod@streams#seed" takes its own streams and seed). The walk
(the Metropolis test against the current structure) compares the objectives of PLAN only. With --verify, a
candidate better than the best by PLAN is also scored on the stages of VERIFY (e.g. larger samples, or more
keys and streams), and becomes the best only if it is also better by VERIFY: so the best structure is the
best by both, while the walk takes only the cheaper PLAN (the two objectives are in different units, as
their samples differ, and are never compared with each other). Each plan is one testu01_stest --plan process.

The moves are those of sa: a new rotation amount, a new op type (A, X, R), a new destination or source
word, or a swap of two adjacent ops, among the ops from FREEZE to MOVES (default the smallest M of PLAN;
the later ops are kept); with --sub, a new op type may also be S (a subtraction, as sa -S). With --alt N,
the first N ops alternate R and A (or S with --sub), from an R: their moves keep their kind. With
--max-sub K, a candidate has at most K S ops (S is for sparse keys; many make a structure obscure). A candidate
must be arx::valid, propagate every key word by DEADLINE ops and repeat no op (as sa -R -P -D; checked
by arx.py, as arx.h). With --chain, the structure and the candidates are chained (chain.py: R and A or S alternate,
and every op continues the previous one by a link or a fold), and the moves are those of chain.py.

The Metropolis test draws the threshold first and passes it to testu01_stest, which stops the tests of a
candidate once its z-score is above it: so a candidate failing badly costs only its first failing tests. The
verification stops likewise once the candidate is worse than the best by VERIFY. With --verify-margin D, only a
candidate better than the best by more than D by PLAN is verified: when PLAN is a noisy screen (e.g. smaller samples),
the near neighbours of the best pass it by chance, and each would cost a verification.

With --resample N, the samples of PLAN move to fresh counters every N iterations: the offset of every stage plus
e * 2^44 for the e-th set (from 1, so apart from the counters of VERIFY and of margin.py, which start below 2^44), the
current and the best structures scored again on them. A long walk on fixed samples fits them, finding structures
better by PLAN only (when PLAN is a screen of small samples); on a set of samples for N iterations only, it can't.
Order the stages (and the keys of their lists) to fail early: the cheap and discriminating ones first.

With --log-sum, the objective is instead the sum of log(1 + z) over the keys, step counts and counter orders of the
stages (testu01_stest --log_sum), a test failing completely (e.g. running out of its counters) counting as z = 1e6:
for structures failing completely somewhere, whose largest z-score is infinite (and so ranks nothing); the
temperatures and the limits are then in that unit, and the stopping of the tests at the threshold is kept.

With --touch LO:HI, every word is used (as the destination or the source of an op) by LO to HI ops of a candidate, so
that the structure does not lean on a few words (the structure must be so too).

With --gate M, a candidate is first judged by the differential metric (rank, reading the candidates from stdin: the
largest bias over 32 keys at 2^24 counter pairs, at the last 11 depths), and rejected without the tests unless its
margin (the length minus the last biased depth) is at least M: the metric is a necessary condition, cheap (a few
seconds), and the tests choose among the structures passing it. The structure must pass it too. A rank taking more than
GATE_TIMEOUT seconds for a structure (stuck) is killed and run again.

With --resume, the scores of LOG (of an interrupted run with the same arguments) are taken again instead of running
the tests: the walk, whose randomness comes from --seed, replays to where the run stopped (in a few seconds), and goes
on from there. (A score near a Metropolis limit may differ by the rounding of the log, the walk then going another way.)

Every scored structure is logged to LOG ("plan<TAB>z<TAB>stopped<TAB>structure", "verify<TAB>..."); the progress
and the best structures are printed to stdout ("it N best Z<TAB>structure", "end Z<TAB>structure"; Z is the
objective by VERIFY with --verify, followed by "(plan Z')").
"""
import argparse
import dataclasses
import math
import os
import random
import select
import shutil
import signal
import subprocess
import sys
import tempfile

import arx
import chain
from arx import Arx, Kind

RESAMPLE_STRIDE = 1 << 44  # the counters between the sets of samples of --resample

DEFAULT_STEST = os.path.join(os.path.dirname(os.path.abspath(__file__)), "build", "testu01_stest")
DEFAULT_RANK = os.path.join(os.path.dirname(os.path.abspath(__file__)), "build", "rank_gpu")


def alternates(a: Arx, n: int) -> bool:
    """the first n ops alternate R and an additive op (A or S), from an R"""
    return all((o.kind is Kind.Rot) == (i % 2 == 0) and o.kind is not Kind.Xor for i, o in enumerate(a[:n]))


def mutate(a: Arx, lo: int, hi: int, rnd: random.Random, kinds: list[Kind], alt: int = 0) -> Arx | None:
    c = list(a)
    i = rnd.randrange(lo, hi)
    o = c[i]
    k = rnd.random()
    if k < 0.4 and o.kind is Kind.Rot:
        o = dataclasses.replace(o, r=rnd.randrange(1, 32))
    elif k < 0.6:
        if i < alt:  # keep the kind: R stays R, an additive op may become the other one
            if o.kind is Kind.Rot or Kind.Sub not in kinds:
                return None
            o = dataclasses.replace(o, kind=Kind.Sub if o.kind is Kind.Add else Kind.Add)
        else:
            t = rnd.choice(kinds)
            o = dataclasses.replace(o, kind=t, r=rnd.randrange(1, 32) if t is Kind.Rot else 0)
    elif k < 0.75:
        o = dataclasses.replace(o, d=rnd.randrange(arx.NUM_WORDS))
    elif k < 0.9:
        o = dataclasses.replace(o, s=rnd.randrange(arx.NUM_WORDS))
    elif i + 1 < hi and i + 1 >= alt:
        c[i], c[i + 1] = c[i + 1], c[i]
        o = c[i]
    c[i] = o
    if o.d == o.s:
        return None
    return c


def plan_ms(plan):
    """the step counts of the stages of a plan"""
    ms = set()
    with open(plan) as f:
        for line in f:
            w = line.split()
            if w and not w[0].startswith("#"):
                ms.update(int(x) for x in w[0].split(","))
    return ms


class Interrupted(Exception):
    pass


def interrupted(*_):
    raise Interrupted


def main():
    signal.signal(signal.SIGTERM, interrupted)
    ap = argparse.ArgumentParser(description=__doc__, formatter_class=argparse.RawDescriptionHelpFormatter)
    ap.add_argument("--seed", type=int, default=1)
    ap.add_argument("--iters", type=int, default=1500)
    ap.add_argument("--t0", type=float, default=2.0, help="the initial temperature (in z-score)")
    ap.add_argument("--t1", type=float, default=0.2, help="the final temperature")
    ap.add_argument("--freeze", type=int, default=0, help="the first ops kept")
    ap.add_argument("--moves", type=int, help="the ops moved are those before this one (default the smallest M of PLAN)")
    ap.add_argument("--sub", action="store_true", help="allow S (subtraction) ops in the moves")
    ap.add_argument("--max-sub", type=int, metavar="K", help="at most K S ops in a candidate (see above)")
    ap.add_argument("--alt", type=int, default=0, metavar="N", help="the first N ops alternate R and A/S (see above)")
    ap.add_argument("--chain", action="store_true", help="the structures are chained, the moves those of chain.py")
    ap.add_argument("--deadline", type=int, default=12)
    ap.add_argument("--verify", help="the plan scored for a candidate better than the best by PLAN (see above)")
    ap.add_argument("--verify-below", type=float, default=math.inf, metavar="Z",
                    help="verify only a candidate whose z-score is below Z (far failing ones need no verification)")
    ap.add_argument("--verify-margin", type=float, default=0, metavar="D",
                    help="verify only a candidate better than the best by more than D by PLAN (see above)")
    ap.add_argument("--resample", type=int, default=0, metavar="N",
                    help="move the samples of PLAN to fresh counters every N iterations (see above)")
    ap.add_argument("--log", dest="logz", action="store_true", help="anneal log(1 + z) instead of z (for structures failing grossly,\n"
                    "whose z-scores span orders of magnitude; the temperatures are then in that unit)")
    ap.add_argument("--log-sum", dest="logsum", action="store_true",
                    help="anneal the sum of log(1 + z) of testu01_stest --log_sum instead of the largest z (see above)")
    ap.add_argument("--touch", metavar="LO:HI", help="every word used by LO to HI ops (see above)")
    ap.add_argument("--gate", type=int, metavar="M",
                    help="reject the candidates whose margin by rank is below M (see above)")
    ap.add_argument("--stest", default=DEFAULT_STEST, help="testu01_stest (default build/testu01_stest)")
    ap.add_argument("--gate-timeout", type=float, default=300,
                    help="the seconds of rank per structure before it is killed and run again")
    ap.add_argument("--rank", default=DEFAULT_RANK, help="rank of --gate (default build/rank_gpu)")
    ap.add_argument("--resume", action="store_true",
                    help="replay the scores of LOG, for an interrupted run (see above)")
    ap.add_argument("--pidfile", help="write the process ID to this file (removed at the end)")
    ap.add_argument("structure", help="the initial structure")
    ap.add_argument("plan", help="the stages of the objective (see above)")
    ap.add_argument("log")
    a = ap.parse_args()
    if a.logz and a.logsum:
        ap.error("--log and --log-sum are exclusive")
    rnd = random.Random(a.seed)
    m0 = a.moves or min(plan_ms(a.plan))
    cur = arx.parse(a.structure)
    if not alternates(cur, a.alt):
        ap.error(f"the first {a.alt} ops of the structure do not alternate R and A/S")
    if a.chain and (v := chain.violation(cur)):
        ap.error(f"the structure is not chained: {v}")
    nsub = lambda ops: sum(o.kind is Kind.Sub for o in ops)
    tlo, thi = map(int, a.touch.split(":")) if a.touch else (0, 1 << 30)

    def balanced(ops):
        # every word used by tlo to thi ops
        n = [0] * arx.NUM_WORDS
        for o in ops:
            n[o.d] += 1
            n[o.s] += 1
        return tlo <= min(n) and max(n) <= thi

    if not balanced(cur):
        ap.error(f"the structure does not use every word by {a.touch} ops")
    if a.max_sub is not None and nsub(cur) > a.max_sub:
        ap.error(f"the structure has more than {a.max_sub} S ops")
    if a.pidfile:
        with open(a.pidfile, "w") as f:
            print(os.getpid(), file=f)

    def scorer(plan):
        return subprocess.Popen([a.stest, f"--plan={plan}", f"--deadline={a.deadline}"] + (["--log_sum"] if a.logsum else []),
                                stdin=subprocess.PIPE, stdout=subprocess.PIPE, stderr=subprocess.DEVNULL, text=True, bufsize=1)

    tmp = tempfile.mkdtemp(prefix="sa_stat_")

    def plan_at(e):
        # PLAN with the counters of its stages moved by e * RESAMPLE_STRIDE (e = 0: PLAN itself)
        if e == 0:
            return a.plan
        path = os.path.join(tmp, f"plan_{e}")
        with open(a.plan) as f, open(path, "w") as g:
            for line in f:
                w = line.split()
                if w and not w[0].startswith("#"):
                    line = " ".join(w[:4] + [str((int(w[4]) if len(w) > 4 else 0) + e * RESAMPLE_STRIDE)]) + "\n"
                g.write(line)
        return path

    procs = {"plan": scorer(plan_at(1 if a.resample else 0))}
    if a.verify:
        procs["verify"] = scorer(a.verify)

    def start_rank():
        p = subprocess.Popen([a.rank, "-"], stdin=subprocess.PIPE, stdout=subprocess.PIPE, stderr=subprocess.DEVNULL,
                             text=True, bufsize=1)
        if not p.stdout.readline().startswith("#"):
            raise RuntimeError("rank did not start")
        return p

    if a.gate is not None:
        procs["gate"] = start_rank()
    # the scores of LOG for --resume: (epoch of the samples of PLAN, plan, structure) -> (z, stopped), and the margins
    logged, margins = {}, {}
    if a.resume and os.path.exists(a.log):
        e = 1 if a.resample else 0
        for line in open(a.log):
            w = line.rstrip("\n").split("\t")
            if w[0] == "resample":
                e = int(w[1])
            elif w[0] == "gate" and len(w) == 3:
                margins[w[2]] = int(w[1])
            elif w[0] in ("plan", "verify") and len(w) == 4:
                logged[e if w[0] == "plan" else 0, w[0], w[3]] = float(w[1]), w[2] == "1"
        print(f"resume: {len(logged)} scores and {len(margins)} margins in the log", file=sys.stderr, flush=True)
    log = open(a.log, "a")
    if log.tell() and open(a.log, "rb").read()[-1:] != b"\n":
        print(file=log)  # the end of a line cut by the interruption
    cache = {}  # (plan, structure) -> (z, stopped): a stopped z (or logsum, with --log-sum) is only a lower bound
    epoch = [1 if a.resample else 0]  # the samples of PLAN

    def run(kind, st, limit):
        z, stopped = cache.get((kind, st), (None, True))
        if z is None and (k := (epoch[0] if kind == "plan" else 0, kind, st)) in logged:
            z, stopped = cache[kind, st] = logged[k]
        if z is None or (stopped and z <= limit):
            p = procs[kind]
            p.stdin.write(f"{st}\t{limit}\n")
            p.stdin.flush()
            line = p.stdout.readline()
            if not line:
                raise RuntimeError(f"the scorer {kind} exited")
            f = dict(x.split("=", 1) for x in line.rstrip("\n").split("\t")[1:-1])
            z, stopped = float(f["logsum" if a.logsum else "max_z"]), f["stopped"] == "1"
            cache[kind, st] = z, stopped
            print(f"{kind}\t{z:.3f}\t{int(stopped)}\t{st}", file=log, flush=True)
        return z

    def gated(ops):
        # whether the margin of the structure by rank is at least GATE
        if a.gate is None:
            return True
        st = arx.to_string(ops)
        if st not in margins:
            for attempt in range(3):
                p = procs["gate"]
                p.stdin.write(st + "\n")
                p.stdin.flush()
                # a line per structure, so nothing is buffered before it; a rank stuck (e.g. in a wait of the GPU
                # driver) is killed after GATE_TIMEOUT seconds and started again
                if select.select([p.stdout], [], [], a.gate_timeout)[0]:
                    line = p.stdout.readline()
                    if line:
                        break
                    print(f"the gate exited ({p.wait()}), again", file=sys.stderr, flush=True)
                else:
                    print(f"the gate is stuck on {st}, again", file=sys.stderr, flush=True)
                    p.kill()
                    p.wait()
                procs["gate"] = start_rank()
            else:
                raise RuntimeError("the gate failed 3 times")
            margins[st] = int(line.split("\t")[0])
            print(f"gate\t{margins[st]}\t{st}", file=log, flush=True)
        return margins[st] >= a.gate

    # the objective is z, log(1 + z) with --log, or the logsum with --log-sum; testu01_stest takes its limits in z
    obj = (lambda z: math.log1p(z)) if a.logz else (lambda z: z)
    zlim = (lambda o: math.expm1(o) if o < 700 else math.inf) if a.logz else (lambda o: o)

    def score(kind, ops, limit):
        # the objective of the plan kind, or a lower bound of it above limit
        return obj(run(kind, arx.to_string(ops), zlim(limit)))

    def verified(ops, bv):
        # the objective of VERIFY of a candidate better than the best by PLAN (a lower bound above bv, the best's)
        return score("verify", ops, bv)

    def tag(bz, bv):
        return f"{bv:.2f} (plan {bz:.2f})" if a.verify else f"{bz:.2f}"

    # the kinds of the moves, in the order of arx.Kind (A, X, R, S), which rnd.choice takes
    kinds = [k for k in Kind if a.sub or k is not Kind.Sub]
    try:
        if not gated(cur):
            raise SystemExit(f"the structure fails the gate (margin {margins[arx.to_string(cur)]})")
        cz = score("plan", cur, math.inf)  # cz, bz: the objectives of the current and the best structures by PLAN
        bv = verified(cur, math.inf) if a.verify else None  # the best's by VERIFY
        best, bz = cur, cz
        print(f"start {tag(bz, bv)}", flush=True)
        for it in range(a.iters):
            temp = a.t0 * (a.t1 / a.t0) ** (it / max(1, a.iters - 1))
            if a.resample and it and it % a.resample == 0:
                e = epoch[0] = 1 + it // a.resample
                procs["plan"].stdin.close()
                procs["plan"].wait()
                procs["plan"] = scorer(plan_at(e))
                for k in [k for k in cache if k[0] == "plan"]:
                    del cache[k]
                print(f"resample\t{e}", file=log, flush=True)
                cz, bz = score("plan", cur, math.inf), score("plan", best, math.inf)
                print(f"it {it} resample {e}: cur {cz:.2f} best {tag(bz, bv)}", flush=True)
            cand = None
            while cand is None:
                if a.chain:
                    c = chain.mutate(cur, a.freeze, m0, rnd, a.sub)
                    if c and not chain.chained(c):
                        c = None
                else:
                    c = mutate(cur, a.freeze, m0, rnd, kinds, a.alt)
                if c and arx.valid(c) and arx.keys_propagated_by(c, a.deadline) and not arx.repeated(c) and \
                        alternates(c, a.alt) and (a.max_sub is None or nsub(c) <= a.max_sub) and balanced(c):
                    cand = c
            limit = cz - temp * math.log(1 - rnd.random())  # accepted if z <= limit (Metropolis, by PLAN)
            z = score("plan", cand, limit) if gated(cand) else math.inf
            if z <= limit:
                cur, cz = cand, z
                if z < bz:
                    if not a.verify:
                        best, bz = cand, z
                        print(f"it {it} best {tag(bz, bv)}\t{arx.to_string(best)}", flush=True)
                    elif zlim(z) < a.verify_below and z < bz - a.verify_margin and \
                            (v := verified(cand, bv)) < bv:
                        best, bz, bv = cand, z, v
                        print(f"it {it} best {tag(bz, bv)}\t{arx.to_string(best)}", flush=True)
            if it % 100 == 0:
                print(f"it {it} T={temp:.2f} cur {cz:.2f} best {tag(bz, bv)}", flush=True)
        print(f"end {tag(bz, bv)}\t{arx.to_string(best)}", flush=True)
    except (KeyboardInterrupt, Interrupted):
        print("interrupted (go on with --resume)", file=sys.stderr, flush=True)
        for p in procs.values():
            p.terminate()  # testu01_stest and rank stop at their next safe point
        return 3
    finally:
        for p in procs.values():
            try:
                p.stdin.close()
            except BrokenPipeError:
                pass
            p.wait()
        shutil.rmtree(tmp, ignore_errors=True)
        if a.pidfile:
            os.remove(a.pidfile)


if __name__ == "__main__":
    sys.exit(main())
