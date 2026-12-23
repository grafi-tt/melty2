# Search of the melty2 kernel

This document describes how the 19-step kernels of melty2 0.1 and 0.2 were derived from the original 22-step kernel, through the 20-step kernel of the development versions, and how they were evaluated. The tools are in [search/](../search/) (Apache License 2.0; `testu01_stest` also under the license of TestU01), and the structures that were the leading candidates, with their C sources, are in [searched_kernels/](searched_kernels/).

## Goals and constraints

* The output is one 32bit word per counter, and the key is six 32bit words `v[0..5]` with the counter injection `v0 ^= lo; v1 += hi; v2 ^= hi; v3 += lo`.
* Only 32bit additions, subtractions, xors and rotations are used. Multiplications are avoided, as some accelerators (e.g. MN-Core) have no integer multiplier, and optimizations that only help x86 are avoided.
* Fewer steps than the original 22 (18 was aimed at, and 19 at most), with a safety margin: the steps that can be removed from the end with the statistical tests still passing. When a huge number of threads each use their own seed, keys with a structure appearing with a probability around 2^-32 (e.g. a zero word) do appear, so the targets are a margin of 3 steps for random keys, for the weak keys of probability about 2^-32 and for interleaved counter streams (a stream number in the high bits of the counter), 2 steps for the weak keys of about 2^-48, and 1 step for those of about 2^-64.
* The keys are derived by ChaCha8, so related keys (keys differing in a few bits) appear only with a negligible probability, and are not judged.

Structures are written as `A d s` (`v[d] += v[s]`), `S d s` (`v[d] -= v[s]`), `X d s` (`v[d] ^= v[s]`) and `R d s r` (`v[d] = rotl(v[d] ^ v[s], r)`) separated by `;`, and the output of a prefix of `m` ops is the word written by its last op. The original kernel is

```
R1 0 7;A2 1;R3 2 9;A4 3;R5 4 13;A0 5;R2 0 18;A4 2;R1 4 16;A3 1;R3 5 12;A0 3;R1 0 8;A2 1;R3 2 7;A3 4;R0 3 9;A1 0;R2 1 13;A3 2;R0 3 18;A0 2
```

It was designed by hand. The author found empirically that the order of dependencies of its first 12 ops, 0-1-2-3-4-5-0-2-4-1-3-5-0 (each op mixing a word into the next of the order), passes statistical tests more easily than the plain order 0-1-2-3-4-5-0-1-2-3-4-5-0. The automated tests of the 19-step search confirmed it (see below).

the kernel of melty2 0.1 (`a7w`) is

```
R1 3 7;S2 1;R3 2 18;X1 3;R4 1 4;A3 4;R5 3 16;S0 5;R0 3 19;A1 0;R2 0 26;A0 2;R3 0 10;R0 3 29;R1 0 19;S0 1;R0 2 24;R0 3 23;A0 1
```

and the kernel of melty2 0.2 (`hyb7595`) is

```
R2 3 6;S1 2;R0 1 19;A1 0;R3 1 22;S1 3;R5 1 11;A4 5;R4 1 19;S4 3;R5 4 25;S4 5;R0 4 16;S4 0;R2 4 11;S2 4;R5 2 31;A5 0;R5 2 6
```

## Counter-differential bias metric

A counter-based generator must make the outputs for nearby counters look unrelated. The metric ([search/metric.h](../search/metric.h)) measures how far this property holds at every intermediate depth of a structure.

* For a key and random base counters `c`, the outputs at the depth `m` are compared between `c` and `c + delta`, where `delta = 2^j` for `j` in 0..7 (the lower word) and 32..39 (the upper word).
* The top 8 bits of `rotl(diff, 4w)` are histogrammed, for the addition difference and the xor difference, and for the 8 windows `w = 0..7`, so every bit position of the difference is observed.
* The bias of the key at the depth `m` is the sum over (delta, kind, window) of `(chi2 - 255) / n`, where `n` is the number of counter pairs. For an ideal generator, it is 0 with the standard deviation `sqrt(2 * 255 * 256) / n`.

The margin of a structure by the metric is its length minus the last depth whose maximum bias over keys is clearly above the noise. The bias decreases roughly by one or two orders of magnitude per step, so a resolution of 2^22 to 2^28 pairs per delta identifies the depth within about one step.

The metric is fast, but it has blind spots. The least significant bits of ARX outputs mix slowly (an addition has no carry into bit 0), which a bias of the top 8 bits of differences doesn't capture well. More seriously, the 18-step search showed that structures with a good metric still fail tests of BigCrush a few steps before the output for some keys (a sparse `v[3]`) and for counter streams, which the metric doesn't see. So the search of the 18- and 19-step kernels moved to the statistical tests themselves (see below).

## Valid structures

Early searches found structures with good metric values but with ops not affecting the output, or with a key word only xored into the output. Such structures are useless or weak, so the search accepts only structures satisfying the following (`arx::valid` in [search/arx.h](../search/arx.h)):

* every op affects the output, and all the six key words reach the output;
* every key word passes through an addition or a subtraction (as either operand) before the output, so that no word only whitens the output by xor.

## The 20-step kernel of the development versions

[search/sa.cc](../search/sa.cc) searches structures of a fixed length `L` and a fixed number of rotations by simulated annealing of the metric.

* A move changes the destination or the source of an op, the rotation amount (or flips an addition and an xor), swaps two ops, or moves a rotation to another op. One or two moves are applied per iteration, and invalid structures are rejected.
* The objective is the sum of `log10(max(bias_max(m), T))` over the last 11 depths, where `T` is twice the noise level. Minimizing it pushes the biased depths earlier, rather than only reducing the bias of the output.
* The objective is evaluated on 16 keys with 2^20 pairs per delta, a quarter of them with a zero word and another quarter with a word equal to a rotation of another word, so that the search doesn't overfit random keys.

The search for 20 steps started from the first 20 ops of the original kernel, with 10 rotations and 3000 iterations per seed. `gr10_4` (`build/sa_gpu 20 504 3000 ORIG22`) had the largest margin by the metric (4 steps for random keys, against 2 to 3 of the original kernel, and 3 steps for the weak keys of probability about 2^-32), and passed PractRand up to 64GB, BigCrush and the Hamming-weight dependency test; it was the kernel of the development versions. The GPU implementation of the metric ([search/metric_gpu.hip](../search/metric_gpu.hip)) made this feasible: an iteration takes about 0.15 seconds on Radeon RX 6800 (about 50 times faster than a core of Ryzen 9 9950X). `gr10_3` (another seed) was rejected because keys with an all-one `v[4]` showed a reproducible bias in CollisionOver of BigCrush, and the variants with a 160bit key (`e3_r1_1`, `e3_r1_s102`) because of their smaller margins.

## Toward 18 steps

The same annealing for 18 steps found structures with a margin of 4 to 5 steps by the metric (`s801`, `s805`, `or_s806`). Their statistical margins were smaller:

* `s805`, the lead, failed Permutation of BigCrush at 15 steps (3 steps before the output) for keys with a sparse `v[3]` (a zero `v[3]`, or `v[3] = -v[0]`), and for normal keys of some seeds; `s801` and `or_s806` failed tests on counter streams at 15 steps.
* The weakness of a sparse `v[3]` comes from the counter injection: the lower word enters both `v[3] = k3 + lo` and `v[0] = k0 ^ lo`, and the two paths partly cancel when `k3` is zero (or `-k0`). The metric doesn't see it.

To score such weaknesses in a search, the tests of BigCrush were reimplemented on GPU (the library [testu01_gpu](https://github.com/grafi-tt/testu01_gpu), and [search/testu01_stest.hip](../search/testu01_stest.hip) for the structures): the tests of BigCrush for a structure, a number of steps and a key take about 10 seconds of a Radeon RX 6800, instead of about 28 minutes of a CPU core for TestU01, and they fail where TestU01 fails for structures near the boundary.

* [search/margin.py](../search/margin.py) gives the statistical margins of a structure per group of keys: normal keys, weak keys of probability 2^-32 (a zero word, `v[1] = -v[2]`, `v[3]` a rotation of `v[0]`, ...), 2^-48 (two words of weight 2, half-words zero, ...) and 2^-64 (two zero words), and counter streams of several keys. A key fails at `M` steps if a p-value is below 1e-6, 3 are outside [0.001, 0.999], or a test fails completely.
* [search/sa_stat.py](../search/sa_stat.py) anneals a structure against these tests, the objective being the largest z-score of a plan of tests, steps and keys; with `--sub`, it also turns additions into subtractions.

The statistical annealing fixed each weakness it scored, but a test, a key or a stream setting left out of the objective tended to get worse: `s10b` (from `s805`) fixed Permutation but failed SimpPoker on counter streams, and `s12b` failed streams of another setting. After tuning the rotations of `s805` by a coordinate descent of the tests (`s805d`), annealing it with subtractions (`s805s`), deleting one op of a 19-op extension, and trying heads designed by the user, every 18-step structure still failed completely at 15 steps for normal keys or counter streams. The user's heads came from `u22v` (see below): `u22ta` took the tail of `s805` (with partial rings of three words in the head), and `u22tx`, imitating `s805`, which updates `v[1]` often in its head, updated `v[1]` in place of `v[0]` at the ops 8 and 9 (`A1 5;R2 1 10` for `A0 5;R2 0 10`). With a subtraction at op 8 and the rotations tuned, it became `tx7`, the best 18-step score; changing its tail further (`tx42`, stirring `v[0]`, `v[1]` and `v[2]`) only made the score worse. So the target was relaxed to 19 steps.

## The 19-step kernel of melty2 0.1

The 19-step kernel comes from a 19-op kernel designed by the user (`u19`: xor-rotations and additions alternating, and the last three ops into `v[0]`), whose margin was 2 steps.

1. `sa_stat.py` annealed `u19` on the log of the z-score at a quarter of the samples (as it failed grossly), and then on the full plans at 16 steps. The best, `u22a`, met the targets for normal keys, the weak keys of 2^-32 and 2^-64 and counter streams, and passed TestU01 BigCrush at the reduced steps (16 steps for the normal and weak keys, 18 steps for `v[4] = v[5] = 0`) and for counter streams at 16 steps. But two words of weight 2 (`v[4] = 0x00010001`, `v[5] = 0x80000001`, of probability about 2^-46) failed at 17 steps in the swapped counter order: margin 1, below the target 2.
2. Flipping additions and subtractions of `u22a` (up to 3 of its 9 ops) and a coordinate descent of its rotations ([search/rot_stat.py](../search/rot_stat.py)) gave `a7` (the ops 8, 14 and 16 flipped), which had the best score: the sum of `log(1 + z)` of the largest z-scores of all the keys, steps and counter orders of a plan at the sample sizes of BigCrush (`testu01_stest --log_sum`). But the plan tested normal and weak keys at 17 steps, one more than their target, and `a7` failed the weak keys of a zero `v[5]` at 16 steps.
3. `sa_stat.py` annealed `a7` with the zero `v[5]` at 16 steps added to the plan. The best, `a7w`, met every target, and kept them at fresh counter ranges (the offsets 2^40 and 3 × 2^40). A descent of its rotations found a better score (`a7w21`, the rotation of op 1 changed to 21), but it failed a zero `v[0]` and counter streams at 16 steps, keys outside the plan of the descent, so `a7w` was kept.

Other directions were tried without reaching the targets: other topologies designed by the user (rings of six words twice; partial rings of three words; a ring of five words), joining the head of one structure with the tail of another, and the counter differentials of the 128bit state of the head (`search/state.cc`), which showed which heads leave more bits unmixed but didn't predict the full tests. The rings of six words twice compared the orders of dependencies of the original kernel by the automated tests: `u22y` takes the plain order 0-1-2-3-4-5-0-1-2-3-4-5-0, and `u22z`, `u22zz` and `u22v` the order 0-1-2-3-4-5-0-2-4-1-3-5-0 of the original kernel (`u22v` with `v[2] += v[4]` in place of `v[4] += v[2]` at op 8, and op 9 reading `v[2]` accordingly). The order of the original kernel was better both by the differential metric (`u22z` and `u22zz`: a bias about 4 to 5 times smaller than `u22y` at 17 steps) and by the score after tuning the rotations (99 to 120, against 294 of the plain order), which confirms the empirical choice of the original design. Still, the best of them (`u22v1`, 98.98) scored about twice `a7w` (45.32): the kernel of melty2 0.1 doesn't keep such a hand-designed order, but is the result of the annealing against the statistical tests, which changes the destinations, the sources, the kinds and the rotations of the ops altogether.

## Evaluation of the kernel of melty2 0.1

| Keys | Target | Margin by `margin.py` (GPU) | TestU01 BigCrush (CPU) |
|---|---|---|---|
| normal keys | 3 | ≥ 3 (passes at 16 steps) | passes at 16 steps; passes at 19 steps for the seeds 0 to 15 |
| weak keys of 2^-32 | 3 | ≥ 3 (16) | passes at 16 steps (`v[3]` zero, `v[3] = -v[0]`, `v[1]` zero, `v[1] = -v[2]`, `v[5]` zero) |
| weak keys of 2^-48 | 2 | ≥ 2 (17) | passes at 17 steps (`v[1] = v[0]` and the upper half of `v[3]` zero, `v[3] = 2^31` and the upper half of `v[4]` zero, two words of weight 2) |
| weak keys of 2^-64 | 1 | ≥ 1 (18) | passes at 18 steps (`v[4] = v[5] = 0`) |
| counter streams | 3 | ≥ 3 (16) | passes at 16 steps (2, 16 and 256 streams) |

Both counter orders are tested everywhere, as the lower and the upper word of the counter are injected into different words. In the 21 runs of BigCrush at the reduced steps and the 32 runs of the full kernel (the seeds 0 to 15, both counter orders), no test fails, and the p-values outside [0.001, 0.999] (9 of 3360 and 12 of 5120) are as many as expected by chance, with no test repeated across keys or counter orders. PractRand passes up to 64GB for 2 seeds and 2 weak keys (a zero `v[0]`, an all-one `v[4]`) in both counter orders, and the Hamming-weight dependency test passes up to 10^14 bytes in both counter orders, also with weak keys fixing 32, 48 or 64 bits, while 18, 17 and 16 steps are detected within 10^14 bytes, 17 and 18 steps the most clearly, as their last ops mix less mixed words `v[2]` and `v[3]` into the output. These results are in [statistical_results/](../statistical_results) of the history of the repository before melty2 0.2.

The kernel is almost sequential: the critical path is 30 of its 34 instructions (with the counter injection and rotation instructions). This is intended, as the outputs for many counters are computed in parallel by SIMD lanes or GPU threads, and a sequential dependency mixes the state more per step. Its subtractions cost as much as additions on CPUs, but on GPUs they are slightly slower: an addition can be fused with a preceding xor (AMD) or issued to the multiply-add unit (NVIDIA), and a subtraction apparently not, so the 19-step kernel is 3 to 5% slower than the 20-step one on GPUs.

## Chained structures and the kernel of melty2 0.2

After melty2 0.1, the search continued for a successor of `a7w` that keeps its margins with a more regular structure. Annealing the user's structures against the tests did reach the score of `a7w`, but not its margins: the user's `au64` (`v[2]`, `v[0]`, `v[3]` and `v[1]` updated in this order) was tuned and annealed to `au64a`, with a score close to that of `a7w` (45.50 against 45.43 by the plan of the score, at 17 and 18 steps), and it failed completely at 16 steps for normal keys, weak keys and counter streams. The plan had tested only 17 and 18 steps, so the plans of the following searches (`plans16`) add stages at 16 steps, the step count of the targets (`a7w` 70.24 and `au64a` 166.41 by `plans16`).

The user then restricted the search to *chained* structures ([search/chain.py](../search/chain.py)): xor-rotations alternate with additions or subtractions from the first op, and each op either links the next word to the chain or folds a word back, a word being folded by its last use. Each addition or subtraction thus mixes by carries the word that the preceding xor-rotation has just rotated, and the words are retired one by one into the output word. `chain.py near` gives the chained structures closest to a structure, as starts of the annealing (`a7w`, `a7` and `au64a` gave starts of 72.90 to 86.23 by `plans16`), and `sa_stat.py --chain` keeps the structures chained.

* With 2^24 counter pairs, the differential metric agrees with TestU01 at 16 steps (`a7w` is clean, while `au64a` has a bias about 40 times the noise), so the chained starts were first annealed by the metric (`sa --chain`). All of them reached a margin of 6 steps by the metric, but their ranking by the tests was the opposite of that by the metric: the metric distinguishes structures failing the tests, but it doesn't rank the structures passing it.
* So the metric became a cut: `sa_stat.py --gate 6` rejects a candidate whose margin by the metric (`rank`) is below 6 steps before running the tests, and the tests choose among the rest. Two runs from the chained structures of `au64a` and `a7w` annealed by the metric ended at `g1e6618` (66.18 by `plans16`) and `g2e6784` (67.84). Neither met every target, and their weaknesses were complementary: `g1e6618` failed counter streams at 16 steps (`ctr:4:56`, `ctr:1:63`), and `g2e6784` the weak keys of 2^-48 at 17 steps (`v[3]` = 2^31 with the upper half of `v[4]` zero) and those of 2^-64 at 18 steps at another counter range. All these failures were the Run test at 4 times the samples of BigCrush, which `plans16` didn't include, so the plans `plans16w` add it on 4 stream keys at 16 steps and 4 weak keys of 2^-48 at 17 steps.
* The user preferred structures using the words evenly, as `g2e6784` uses `v[0]` in 15 of its 19 ops; `sa_stat.py --touch 3:10` keeps every word used by 3 to 10 ops.
* The hybrids of the two joined a head of `g1e6618` with a window of the ops of `g2e6784`, with the words of the window relabeled so that the result is chained and every word is used by 3 to 10 ops: 341 hybrids, of which 92 passed the cut of the metric. The best by `plans16w`, `hyb7595` (75.95, against 82.78 of `g1e6618`), takes the first 8 ops of `g1e6618` and the ops 9 to 19 of `g2e6784` (its words 0, 1, 2, 3, 4, 5 as 4, 0, 5, 3, 1, 2). It met every target at the counter offsets 0, 2^40 and 3 × 2^40, the first chained structure to do so. Annealing it further (`sa_stat.py --chain --gate 6 --touch 3:10` by `plans16w`, 1000 iterations) found nothing better, and the annealing of `g1e6618` by `plans16w` ended at 76.77, which wasn't evaluated further.

Relabeling the words `v[0..3]` changes which half of the counter reaches which word first. Of the 12 relabelings of `hyb7595` whose first op reads a word of the lower half of the counter (the other 12 are their images by the swap of the counter halves), the 4 whose first op writes a word of the upper half have a margin of 6 steps by the metric, those whose second op writes a word of the lower half 6 or 5 (with a larger bias), and those whose first op mixes the two words of the lower half 0. The bias differs between the seeds of the keys by about 0.03 to 0.08 in log10, but the differences between the structures are the same for every seed, so one seed orders the structures. Among the best class, `hyb7595` with `v[1]` and `v[2]` exchanged had a bias smaller by 0.03 to 0.04 in log10 for every seed, but the tests (`margin.py` and the scan of the weak keys below) didn't show a difference: both had a few keys just below the threshold, each at a single counter range only. So `hyb7595` was kept.

The output word `v[5]` is written by the last three ops, which take in `v[2]`, `v[0]` and `v[2]` again; each word is used by 4 to 9 of the 19 ops. With rotation instructions, the kernel takes 33 instructions with the counter injection (34 for `a7w`), and its critical path is 30 of them.

## Evaluation of the kernel of melty2 0.2

Before the final tests, all the weak keys of the kinds considered (see the [README](../README.md#weak-keys)) were tested by `margin.py` at the step counts of their targets, in both counter orders: 714 keys of about 2^-32 at 16 steps, 564 of about 2^-48 at 17 steps and 45 of about 2^-64 at 18 steps. One key fell just below the threshold (`v[3]` zero with the upper half of `v[5]` zero, p = 6.7 × 10^-7, 2^-48 at 17 steps); the 25 keys of the smallest p-values, tested again at the counter offsets 2^40 and 3 × 2^40, all passed, and none was low at every offset (that key gave 3.1 × 10^-3 and 4.7 × 10^-4). The keys of the smallest products of the p-values at the three offsets were used for TestU01 BigCrush, PractRand and the Hamming-weight dependency test, in place of those of `a7w` (a zero `v[0]`, an all-one `v[4]`, ...), as the weakest keys depend on the structure.

| Keys | Target | Margin by `margin.py` (GPU) | TestU01 BigCrush (CPU) |
|---|---|---|---|
| normal keys | 3 | ≥ 3 (passes at 16 steps) | passes at 16 steps; passes at 19 steps for the seeds 0 to 15 |
| weak keys of 2^-32 | 3 | ≥ 3 (16) | passes at 16 steps (`v[4]` = 2^21, 2^4 or 2^8, `v[2]` = 2^19 or 2^15, `v[0]` = `rotl(v[2], 18)`) |
| weak keys of 2^-48 | 2 | ≥ 2 (17) | passes at 17 steps (`v[3]` zero with the upper half of `v[5]` zero, two near-equal pairs, `v[5]` all one with the upper half of `v[3]` all one) |
| weak keys of 2^-64 | 1 | ≥ 1 (18) | passes at 18 steps (`v[0]` = 0, `v[5]` = 2^31) |
| counter streams | 3 | ≥ 3 (16) | passes at 16 steps (2, 16 and 256 streams) |

In the 21 runs of BigCrush at the reduced steps and the 32 runs of the full kernel, no test fails, and the p-values outside [0.001, 0.999] (7 of 3360 and 14 of 5120) are as many as expected by chance, with no statistic repeated across keys or counter orders ([bigcrush_result](../statistical_results/bigcrush_result)). PractRand passes up to 64GB for 2 seeds and 2 weak keys (`v[4]` = 2^21, `v[0]` = `rotl(v[2], 18)`) in both counter orders, with 5 "unusual" results in total against 8 of `a7w` ([practrand_result](../statistical_results/practrand_result)). The Hamming-weight dependency test passes up to 10^14 bytes in both counter orders, also with weak keys fixing 32, 48 or 64 bits and with 2 interleaved streams, and, unlike `a7w`, also at 16, 17 and 18 steps, with normal keys and weak keys ([hwd_result](../statistical_results/hwd_result)).

The kernel is 4% faster than `a7w` on a core of Ryzen 9 9950X and 8% faster on Radeon RX 6800 (see the benchmarks of the [README](../README.md)), with one instruction less; on the GPU, it takes 33.5 vector instructions per number against 36.5 of `a7w`.

## Lessons

* The differential metric doesn't see the weaknesses of sparse keys and of counter streams; only statistical tests do. It remains useful to screen structures quickly and to see the depth of the mixing.
* A test, a key, a step count or a stream setting left out of the objective of a search tends to get worse. The objective has to include everything judged, and a candidate has to be validated on keys, seeds and counter ranges outside the objective.
* Permutation and Run of BigCrush depend on the counter range, and their GPU versions need 4 times the samples of BigCrush to predict TestU01.
* A key of one seed can be lucky: `s805` passed Permutation at 15 steps for the seed 1, used in the search at first, and failed for other seeds.
* The plan has to include the step count of the targets: `au64a`, annealed on 17 and 18 steps, failed completely at 16.
* The differential metric is a good cut but a poor ranking: at 2^24 pairs, it rejects structures failing the tests, but among those passing it, its ranking doesn't follow the tests.
* The weakest keys depend on the structure, so the weak keys of the final tests have to be chosen again for each candidate, by a scan of all the weak keys considered.

## Notes

* **Rejection of weak keys**: rejecting keys with both `v[4]` and `v[5]` sparse would remove the worst class, but it isn't adopted, as such keys keep the target margin, and the rejection would make the key derivation more complex and the key distribution non-uniform. If it were adopted in the future, it would change the outputs (see the output stability of the [README](../README.md)).
* **Selecting words from the ChaCha8 block**: the block has more words than the key needs, so each of `v[4]` and `v[5]` could be selected from three words, e.g. by the median or the popcount. Such a selection only makes some weak keys rarer, isn't obvious to readers without a popcount instruction, and makes the key distribution non-uniform; as even the keys of probabilities around 2^-64 keep a margin, the key is the six words of the block as they are.
* **A wider counter**: a third 32bit counter word could only be injected into `v[4]` and `v[5]` without letting differences cancel with the lower word. With the 20-step kernel, a difference in such a word was clearly biased at the output (z = 12 to 37000 depending on the injection), as these words are mixed the slowest. A 96bit counter would need a search with the three-word injection, and likely more steps.
