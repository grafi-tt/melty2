# SPDX-License-Identifier: Apache-2.0
"""The rotation amounts and the additions or subtractions of a structure tuned against the tests of testu01_stest.

The objective is the score of a plan (as testu01_stest --plan, a stage "M[,M...] tests scale keylist [offset]" per
line): the sum of log(1 + z) of the largest z-scores of every key, step count and counter order (testu01_stest
--log_sum, a test failing completely counting as z = 1e6), lower being better. It ranks structures failing badly as
well as those near passing, so it compares rotation sets far from passing, where the largest z-score alone is infinite
for most of them.

The plans are by default the score of doc/kernel_search.md (that of a7w: 45.43, 45.32 by the testu01_stest of the
search), for a structure of L ops: the tests of margin.py at the sample sizes of BigCrush (Permutation and Run at 4
times) one step above the margin targets, the normal keys, the weak keys of 2^-32 and counter streams at L - 2, and the
weak keys of 2^-48 and 2^-64 at L - 1 (the failures at the targets themselves are seen only by margin.py; a structure
scoring well passes them more easily); and the screen, the same at 1/16 of the samples. --plan and --screen give
other plans.

  rot_stat.py score STRUCTURE...         the scores of the structures, without a limit
  rot_stat.py random N STRUCTURE         the scores of N random rotation sets of the structure (stopped at --limit)
  rot_stat.py descent STRUCTURE          a coordinate descent of the rotations of the structure, from its own
  rot_stat.py subs STRUCTURE             the variants of the structure with 1 to --max of its A ops turned into S

A pass of the descent takes every R op in turn: the 30 other amounts of the op are scored by the screen, stopped at
the screen score of the current rotations + SLACK; those of the TOP best below the current + GATE are scored by the
plan, stopped at the best so far, and a candidate better than the best by more than MIN_GAIN (beyond the noise of the
sum over the keys) becomes the current one. The passes are repeated until one improves nothing. --positions takes
only some R ops (their indexes among the R ops, from 0) in the first pass, e.g. to redo a pass stopped midway; --start
gives the plan score of the start, if known.

subs scores the variants of the structure with 1 to MAX (default 3) of its additions turned into subtractions (with
--toggle, of its additions and subtractions turned into the other), stopped at --limit, and prints a line
"SCORE<TAB>ops<TAB>structure" per variant (ops: the numbers of the ops turned, from 1; "-" for the structure itself,
scored first). Only the ops within the largest step count of the plan are turned, as the others are not tested. A
variant already scored completely in LOG is not scored again, so a subs stopped midway resumes.

Every scored structure is logged to LOG ("plan<TAB>score<TAB>min_p<TAB>flagged<TAB>stopped<TAB>rotations<TAB>structure",
the plan being "screen" or "score"); the progress is printed to stdout, and the result as "end SCORE<TAB>structure".
With --resume, the scores in LOG (of an interrupted run with the same arguments and plans) are taken again instead of
running the tests: score, random, descent and subs, whose choices follow the scores, replay to where the run stopped,
and go on from there (a batch interrupted midway is scored again). On SIGTERM or SIGINT, the scorer is killed and the
exit status is 3.

A testu01_stest process scores a batch of structures; one stuck (e.g. in a wait of HIP) is killed after TIMEOUT
seconds per structure and run again, and a batch failing is scored again one by one (a structure failing alone
scores 1e9).
"""
import argparse
import dataclasses
import itertools
import os
import random
import signal
import subprocess
import sys
import tempfile

import arx
from arx import Arx, Kind

DEFAULT_STEST = os.path.join(os.path.dirname(os.path.abspath(__file__)), "build", "testu01_stest")

TESTS = "poker,coupon,gap,maxoft,collision,birthday,fourier"
LONG_TESTS = "permutation,run"
# the keys of the default plans (as margin.py, fewer of them): (keys of TESTS, keys of LONG_TESTS) at L - 2 and L - 1
KEYS_L2 = (["-", "-#2", "5=z", "4=z", "3=z", "-@ctr:8:48#4", "-@ctr:4:56#3", "2=z", "-@ctr:4:48#1", "-@ctr:1:63#4"],
           ["-", "-#2", "5=z", "4=z", "-@ctr:4:48#1", "-@ctr:1:63#4", "-@ctr:8:48#4"])
KEYS_L1 = ([], ["4=z,5=a0x0000ffff", "4=h0x00010001,5=h0x80000001", "4=b0,5=a0xffff0000", "4=z,5=z", "3=z,1=z"])


def default_plan(n_ops: int, scale: float, tmp: str) -> str:
    """the default plan at the scale (1: the score, 1/16: the screen) for a structure of n_ops ops, written in tmp"""
    lines = []
    for m, (keys, long_keys) in ((n_ops - 2, KEYS_L2), (n_ops - 1, KEYS_L1)):
        for tests, ks, sc in ((TESTS, keys, scale), (LONG_TESTS, long_keys, 4 * scale)):
            if ks:
                path = os.path.join(tmp, f"keys_{m}_{tests.split(',')[0]}.lst")
                with open(path, "w") as f:
                    f.write("\n".join(ks) + "\n")
                lines.append(f"{m} {tests} {sc:g} {path}")
    path = os.path.join(tmp, f"plan_{scale:g}")
    with open(path, "w") as f:
        f.write("\n".join(lines) + "\n")
    return path


def rotations(a: Arx) -> list[int]:
    return [o.r for o in a if o.kind is Kind.Rot]


def with_rotations(a: Arx, rots: list[int]) -> Arx:
    it = iter(rots)
    return [dataclasses.replace(o, r=next(it)) if o.kind is Kind.Rot else o for o in a]


class Scorer:
    def __init__(self, stest: str, plans: dict[str, str], log: str, timeout: float, resume: bool = False):
        self.stest, self.plans, self.log, self.timeout = stest, plans, log, timeout
        self.logged = {}  # (plan, structure) -> (score, stopped) of the log, with resume
        if resume and os.path.exists(log):
            with open(log) as f:
                for line in f:
                    w = line.rstrip("\n").split("\t")
                    if len(w) == 7 and w[2] != "failed":
                        self.logged[w[0], w[6]] = float(w[1]), w[4] == "1"
            print(f"resume: {len(self.logged)} scores in the log", file=sys.stderr, flush=True)
            with open(log, "rb+") as f:
                if f.seek(0, os.SEEK_END) and (f.seek(-1, os.SEEK_END), f.read(1))[1] != b"\n":
                    f.write(b"\n")  # the end of a line cut by the interruption

    def __call__(self, kind: str, cands: list[Arx], limit: float = float("inf")) -> list[float]:
        """the scores of the structures by the plan kind ("screen" or "score"), those above limit stopped there"""
        known = {}  # index -> the score in the log: complete, or stopped above limit
        for i, c in enumerate(cands):
            z, stopped = self.logged.get((kind, arx.to_string(c)), (None, False))
            if z is not None and (not stopped or z > limit):
                known[i] = z
        if known:
            todo = [c for i, c in enumerate(cands) if i not in known]
            rest = iter(self(kind, todo, limit) if todo else [])
            return [known[i] if i in known else next(rest) for i in range(len(cands))]
        lim = "1e300" if limit == float("inf") else f"{limit}"
        inp = "".join(f"{arx.to_string(c)}\t{lim}\n" for c in cands)
        cmd = [self.stest, "--log_sum", f"--plan={self.plans[kind]}"]
        for attempt in range(2):
            try:
                out = subprocess.run(cmd, input=inp, capture_output=True, text=True, check=True,
                                     timeout=self.timeout * len(cands)).stdout
                break
            except subprocess.TimeoutExpired:
                if attempt == 1:
                    raise
                print(f"timeout, again: {len(cands)} structures", file=sys.stderr, flush=True)
            except subprocess.CalledProcessError as e:
                print(f"the scorer failed ({e.returncode}) on {len(cands)}: {e.stderr[-1500:]}", file=sys.stderr,
                      flush=True)
                if len(cands) > 1:
                    return [self(kind, [c], limit)[0] for c in cands]
                if attempt == 1:
                    self.write(kind, cands[0], 1e9, {"min_p": "failed", "flagged": "0", "stopped": "0"})
                    return [1e9]
        res = [dict(x.split("=", 1) for x in line.split("\t")[1:-1]) for line in out.splitlines()
               if line.startswith("score\t")]
        if len(res) != len(cands):
            raise RuntimeError(f"{len(res)} scores for {len(cands)} structures:\n{out}")
        for c, f in zip(cands, res):
            self.write(kind, c, float(f["logsum"]), f)
        return [float(f["logsum"]) for f in res]

    def write(self, kind: str, c: Arx, z: float, f: dict[str, str]):
        with open(self.log, "a") as lf:
            print(f"{kind}\t{z:.3f}\t{f['min_p']}\t{f['flagged']}\t{f['stopped']}\t{','.join(map(str, rotations(c)))}\t"
                  f"{arx.to_string(c)}", file=lf)


def descent(a, score: Scorer, cur: Arx):
    best = a.start if a.start is not None else score("score", [cur])[0]
    print(f"start {best:.3f} {rotations(cur)}", flush=True)
    nrot = len(rotations(cur))
    positions = a.positions or list(range(nrot))
    improved = True
    while improved:
        improved = False
        for i in positions:
            r0 = rotations(cur)
            s0 = score("screen", [cur])[0]
            cands = [with_rotations(cur, r0[:i] + [r] + r0[i + 1:]) for r in range(1, 32) if r != r0[i]]
            zs = score("screen", cands, s0 + a.slack)
            order = sorted(range(len(cands)), key=lambda k: zs[k])[:a.top]
            top = [k for k in order if zs[k] < s0 + a.gate]
            print(f"rot {i} screen {s0:.3f}: " + " ".join(f"{rotations(cands[k])[i]}:{zs[k]:.1f}" for k in order) +
                  f" ({len(top)} scored)", flush=True)
            for k in top:
                z = score("score", [cands[k]], best)[0]
                print(f"  {rotations(cands[k])[i]}: {z:.3f}", flush=True)
                if z < best - a.min_gain:
                    best, cur = z, cands[k]
                    improved = True
            print(f"rot {i} now {best:.3f} {rotations(cur)}", flush=True)
        positions = range(nrot)
    print(f"end {best:.3f}\t{arx.to_string(cur)}", flush=True)


def plan_steps(path: str) -> int:
    """the largest step count of the plan (the first field of a stage: M[,M...])"""
    return max(int(m) for line in open(path) if line.strip() and not line.lstrip().startswith("#")
               for m in line.split()[0].split(","))


def subs(a, score: Scorer, st: Arx, steps: int):
    flip = {Kind.Add: Kind.Sub, Kind.Sub: Kind.Add}
    ops = [i for i, o in enumerate(st[:steps]) if o.kind is Kind.Add or (a.toggle and o.kind is Kind.Sub)]
    sets = [()] + [c for k in range(1, a.max + 1) for c in itertools.combinations(ops, k)]
    done = {}  # the structures scored completely in the log
    if os.path.exists(a.log):
        for line in open(a.log):
            w = line.rstrip("\n").split("\t")
            if len(w) == 7 and w[0] == "score" and w[4] == "0":
                done[w[6]] = float(w[1])
    variants = [(c, [dataclasses.replace(o, kind=flip[o.kind]) if i in c else o for i, o in enumerate(st)])
                for c in sets]

    def show(z, c, v):
        print(f"{z:.3f}\t{','.join(str(i + 1) for i in c) or '-'}\t{arx.to_string(v)}", flush=True)
    todo = [(c, v) for c, v in variants if arx.to_string(v) not in done]
    print(f"{len(variants)} variants, {len(variants) - len(todo)} in the log", file=sys.stderr, flush=True)
    for c, v in variants:
        if arx.to_string(v) in done:
            show(done[arx.to_string(v)], c, v)
    for c, v in todo:  # one by one, so that every variant is shown as soon as it is scored
        show(score("score", [v], a.limit)[0], c, v)


def interrupted(*_):
    raise KeyboardInterrupt


def main():
    signal.signal(signal.SIGTERM, interrupted)  # as SIGINT: subprocess.run kills the scorer
    ap = argparse.ArgumentParser(description=__doc__, formatter_class=argparse.RawDescriptionHelpFormatter)
    ap.add_argument("--plan", help="the plan of the score (default: see above)")
    ap.add_argument("--screen", help="the plan of the screen of descent (default: see above)")
    ap.add_argument("--log", required=True, help="the log of the scored structures (appended)")
    ap.add_argument("--limit", type=float, default=float("inf"), help="random, subs: the score at which the tests stop")
    ap.add_argument("--seed", type=int, default=1, help="random: the seed of the rotation sets")
    ap.add_argument("--top", type=int, default=3, help="descent: the screened amounts scored by the plan, at most")
    ap.add_argument("--slack", type=float, default=20, help="descent: the screen stops at the current + SLACK")
    ap.add_argument("--gate", type=float, default=3,
                    help="descent: only those screened below the current + GATE are scored")
    ap.add_argument("--min-gain", type=float, default=1, help="descent: the improvement taken, at least")
    ap.add_argument("--positions", type=lambda s: [int(x) for x in s.split(",")],
                    help="descent: the R ops of the first pass (indexes among the R ops)")
    ap.add_argument("--start", type=float, help="descent: the score of the start, if known")
    ap.add_argument("--max", type=int, default=3, help="subs: the ops turned, at most")
    ap.add_argument("--toggle", action="store_true", help="subs: the S ops too (turned into A)")
    ap.add_argument("--timeout", type=float, default=600, help="the seconds per structure before a scorer is run again")
    ap.add_argument("--stest", default=DEFAULT_STEST, help="testu01_stest (default build/testu01_stest)")
    ap.add_argument("--resume", action="store_true", help="take the scores of LOG again (see above)")
    ap.add_argument("--pidfile", help="write the process ID to this file (removed at the end)")
    ap.add_argument("cmd", choices=["score", "random", "descent", "subs"])
    ap.add_argument("args", nargs="+", help="score: STRUCTURE...; random: N STRUCTURE; descent, subs: STRUCTURE")
    a = ap.parse_args()
    try:
        structs = [arx.parse(s) for s in (a.args[1:] if a.cmd == "random" else a.args)]
        n = int(a.args[0]) if a.cmd == "random" else 0
    except ValueError as e:
        ap.error(str(e))
    if a.cmd != "score" and len(structs) != 1:
        ap.error(f"{a.cmd} takes one structure")
    if a.pidfile:
        with open(a.pidfile, "w") as f:
            print(os.getpid(), file=f)
    try:
        with tempfile.TemporaryDirectory() as tmp:
            n_ops = len(structs[0])
            plans = {"score": a.plan or default_plan(n_ops, 1, tmp),
                     "screen": a.screen or default_plan(n_ops, 1 / 16, tmp)}
            if not a.plan and any(len(s) != n_ops for s in structs):
                ap.error("the default plan takes structures of one length")
            score = Scorer(a.stest, plans, a.log, a.timeout, a.resume)
            if a.cmd == "score":
                for s in structs:
                    print(f"{score('score', [s])[0]:.3f}\t{arx.to_string(s)}", flush=True)
            elif a.cmd == "random":
                rnd = random.Random(a.seed)
                nrot = len(rotations(structs[0]))
                cands = [with_rotations(structs[0], [rnd.randint(1, 31) for _ in range(nrot)]) for _ in range(n)]
                for i in range(0, n, 20):  # in batches, so that the log grows
                    for c, z in zip(cands[i:i + 20], score("score", cands[i:i + 20], a.limit)):
                        print(f"{z:.3f}\t{arx.to_string(c)}", flush=True)
            elif a.cmd == "descent":
                descent(a, score, structs[0])
            else:
                subs(a, score, structs[0], plan_steps(plans["score"]))
    except KeyboardInterrupt:
        print("interrupted (go on with --resume)", file=sys.stderr, flush=True)
        return 3
    finally:
        if a.pidfile and os.path.exists(a.pidfile):
            os.remove(a.pidfile)


if __name__ == "__main__":
    sys.exit(main())
