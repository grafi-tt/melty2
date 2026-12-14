# Kernel search tools

Tools used to design the melty2 kernel: the counter-differential bias metric, the simulated annealing search of ARX structures, the evaluation of structured ("weak") keys, and generators of output streams for statistical test suites. See [doc/kernel_search.md](../doc/kernel_search.md) for the method and the results.

The code in this directory is distributed under the [Apache License 2.0](LICENSE), unlike the rest of melty2 (CC0).

## Build

```sh
cmake -B build && cmake --build build   # build/{prof,rank,sa,weakkeys}_cpu, build/check and build/state
cmake -B build -DMELTY2_SEARCH_GPU=ON     # also build/{prof,rank,sa,weakkeys}_gpu, with the GPU metric (HIP or CUDA)
cmake -B build -DMELTY2_SEARCH_STEST=ON   # also build/testu01_stest, with the library testu01_gpu
cmake -B build -DMELTY2_VERIFY_PRACTRAND=ON -DMELTY2_VERIFY_HWD=ON  # also build/practrand and build/hwd32 (downloaded)
```

The library testu01_gpu of `testu01_stest` is the submodule `third_party/testu01_gpu` (of [grafi-tt/testu01_gpu](https://github.com/grafi-tt/testu01_gpu)), checked out by `git clone --recursive`, or by `git submodule update --init search/third_party/testu01_gpu` afterwards.

Options:

* `MELTY2_SEARCH_CPU` (ON): the tools with the CPU metric, `check` and `state`.
* `MELTY2_SEARCH_GPU` (OFF): the tools with the GPU metric.
* `MELTY2_SEARCH_STEST` (OFF): `testu01_stest`, with an installed [testu01_gpu](https://github.com/grafi-tt/testu01_gpu) (found by `find_package`, e.g. with `CMAKE_PREFIX_PATH`), or else the submodule `third_party/testu01_gpu` built along with its options (`TESTU01_GPU_HOST_FLAGS=-march=native` for the SIMD of the host in LinearComp, and TestU01 as below).
* `MELTY2_SEARCH_GPU_BACKEND` (HIP if a HIP compiler is found, else CUDA): the GPU backend of the two above, `HIP` (ROCm) or `CUDA`; the GPU code is written once ([common/gpu_runtime.h](common/gpu_runtime.h)), and `third_party/testu01_gpu` built along takes the same backend (an installed one must be of it). The two give the same results (the metric and the tests compared on a Radeon RX 6800 and a GeForce RTX 4070 Laptop GPU).
* `MELTY2_SEARCH_NATIVE` (ON): `-march=native` for the code of the CPU (not the GPU code).
* `MELTY2_VERIFY` (ON): `generate`, the output streams of structures given at run time (see below).
* `MELTY2_VERIFY_BCSUB` (OFF): `bcsub`, tests of [TestU01](http://simul.iro.umontreal.ca/testu01/tu01.html) on them ([verify/bcsub/](verify/bcsub)).
* `TESTU01_GPU_BUILD_TESTU01` (ON): TestU01 for `bcsub` and the submodule `third_party/testu01_gpu` built along, by the CMake modules of the submodule (so `bcsub` needs it checked out): built from its source, a fixed commit downloaded from GitHub (see testu01_gpu), once for both; with OFF, an installation of TestU01 (found by CMake, under `TestU01_ROOT` if given).
* `MELTY2_VERIFY_PRACTRAND` (OFF): `practrand`, [PractRand](https://pracrand.sourceforge.net/) on them, with `RNG_test` of PractRand 0.94 (public domain). Its source is downloaded from SourceForge at the configuration (checked by its SHA-256), and patched by [verify/practrand/](verify/practrand) (`patch` is required): `show_checkpoint()` of `RNG_test` ends without returning its value, by which current GCC builds an `RNG_test` crashing after its first report, and some includes differ from the headers in case.
* `MELTY2_VERIFY_HWD` (OFF): `hwd32`, the [Hamming-weight dependency test](https://prng.di.unimi.it/hwd.php) of 32bit words, on them. Its source `hwd.c` (GPL, so `hwd32` is GPL as well) is downloaded from [vigna/hwd-repr](https://github.com/vigna/hwd-repr) at a fixed commit (checked by its SHA-256), and built with [verify/hwd/](verify/hwd) (its `main` renamed and called by that of `hwd_main.cc`); the test is the same as that of `hwd.c` at prng.di.unimi.it, which differs in comments and in the allocation of memory.
* `CMAKE_HIP_ARCHITECTURES` (gfx1030): the GPU architectures of the HIP code.
* `CMAKE_CUDA_ARCHITECTURES` (native, the GPUs of the build machine): the GPU architectures of the CUDA code.

The tools are written in C++20, and the GPU metric in HIP or CUDA (C++20 as well), as they log by [abseil](https://abseil.io/docs/cpp/guides/logging) (`LOG` and `CHECK` to stderr; the results go to stdout), whose installed package (`find_package(absl)`, e.g. `dev-cpp/abseil-cpp`) is required and is built in C++20 on current systems. `melty2_init.c` of the library is compiled as C, and so is `verify/hwd/prngs_hwd.c`, which is included into `hwd.c`. The GPU metric is about 50 times faster than the single-threaded CPU one (Radeon RX 6800 vs a core of Ryzen 9 9950X). The CPU and GPU tools compute the same statistic, but use different random counters, so they agree only statistically.

The tools are checked to build and run only on Ubuntu 26.04, and assume its compilers, CMake and Python (3.14, for the scripts). The tools of `verify/` also run the C++ compiler of the build at run time (see below).

## Structures

A structure is written as ops separated by `;`, after the counter injection `v0 ^= lo; v1 += hi; v2 ^= hi; v3 += lo`:

* `A d s`: `v[d] += v[s]`
* `X d s`: `v[d] ^= v[s]`
* `R d s r`: `v[d] = rotl(v[d] ^ v[s], r)`
* `S d s`: `v[d] -= v[s]` (used by the search only with `sa --subtract`)

The kernel of melty2 0.1 is `arx::kMelty2` in [arx.h](arx.h), and `build/check` confirms that it computes the same outputs as `include/melty2_internal_kernel.h`. [candidates.txt](candidates.txt) lists the structures compared in the search.

## Tools

The tools take the required arguments as positional arguments, and the optional ones as flags: those of C++ by [abseil's flags](https://abseil.io/docs/cpp/guides/flags) (`--name=value` or `--name value`; a boolean flag `--name`, or `--noname`; `--help` lists them; no short forms, and flags and positional arguments in any order, `--` ending the flags); those of Python by `argparse`.

The C++ tools but `prof` and `check` stop at their next safe point on SIGINT or SIGTERM (a structure or key of `rank`, `weakkeys`, `state` and `testu01_stest`, an iteration of `sa`), exiting with the status 3, and a second one quits at once ([common/signal.h](common/signal.h): a thread waits for the signals, and the tools poll a flag); the results printed so far are kept, a structure of the score modes stopped midway printing no line.

* `prof [--seed=N] [--weak_words=N] [--pidfile=F] structure mlo mhi nkeys n`

  The bias profile at the depths `mlo` to `mhi`, as the mean and the maximum over random keys, with `n` counter pairs per key and delta. The keys are from `seed` (default 1), and with `weak_words` > 0, some of them have a zero word or a rotation relation among the first `weak_words` words (see [metric.h](metric.h)).

* `sa [--nkeys=N] [--pairs=N] [--weak_words=N] [--keyset=N] [--objective=N] [--checkpoint=F] [--pidfile=F] [--subtract] [--reject_repeats] [--common_seeds] [--propagate_keys] [--freeze=K] [--key_deadline=K] [--rotations_only] [--chain] L seed iters init`

  Simulated annealing of an `L`-op structure starting from the first `L` ops of `init` (`ORIG22` for the original 22-step kernel). The objective is evaluated on `nkeys` keys (default 16) with `pairs` counter pairs (default 2^20) and `weak_words` (default 6); with `keyset` 1, a quarter of the keys have sparse `v[4]` and `v[5]`. With `objective` 1, structures are compared by the last clearly biased depth first, and then by the default objective. With `checkpoint`, the state is saved every 100 iterations and on SIGUSR1 (and on SIGTERM or SIGINT, then exiting with the status 3), and an existing checkpoint is resumed exactly. With `--subtract`, subtractions are also used, and with `--reject_repeats`, the structures repeating an addition, a subtraction or an xor without any write to its words in between (which merge into one op or cancel) are rejected. With `--common_seeds`, a candidate is compared with the current structure at the same seed. With `--propagate_keys`, the structures where a key word doesn't propagate into the other words (e.g. it is only added to the output at the last op) are rejected. With `--freeze`, the first `freeze` ops of `init` are kept, e.g. to extend a core found with a smaller `L`. With `--key_deadline`, the structures where a key word doesn't propagate into the other words by the first `deadline` ops (e.g. one only added near the output, which the metric can't see as the key is fixed) are rejected. With `--rotations_only`, only the rotation amounts are changed, e.g. to tune a structure designed by hand. The 20-step kernel of the development versions before melty2 0.1 (`gr10_4`) is the result of `build/sa_gpu 20 504 3000 ORIG22`. With `--chain`, the structures are chained (see `chain.py`; `chain.h` in C++): `init` must be, and the moves keep the kinds of the ops.

* `rank [--nkeys=N] [--pairs=N] [--seed=N] [--weak_words=N] [--keyset=N] [--pidfile=F] list`

  The margin of every structure in the list (a structure per line, optionally after a name and a tab), at a high resolution (32 keys including sparse `v[4]` and `v[5]`, and 2^24 pairs by default): the length minus the last depth whose maximum bias over the keys is above 5 times the noise level. As the objective of `sa` is evaluated at a resolution too low to see small biases near the output, `sa` generates candidates, and `rank` judges them. `collect.py FILES...` collects the distinct structures from the outputs of `sa` into such a list. With the list `-`, the structures are read from stdin, each answered as it comes (the gate of `sa_stat.py --gate`).

* `weakkeys [--nbase=N] [--dump=F] [--pidfile=F] structure mlo mhi n list`

  The bias of structured keys given by a list of key modifications (see [keymod.h](keymod.h)), applied to `nbase` base keys (default 2), compared with 64 control keys. With `dump`, the bias of every key is written to the file. The lists used are in [weak/](weak/), and `weak/gen_weak.py [--classes] {weak32|weak48|sweep}` generates them.

* `state [--ops=M] [--words=LIST] [--samples=N] [--threads=T] [--seed=N] [--broken=Z] [--verbose] structure keylist`

  The counter differentials of the state words (default v0..v3, 128 bits) after the first `ops` ops (default 12), for comparing how far the head of structures has mixed the words that the rest of the structure takes. For every key of `keylist` (as `testu01_stest -l`), the state of random counters c is compared with that of c + 2^j for j = 0..63: the flip frequency of every bit of the xor difference, and the chi-squares of the bytes of the xor and the additive differences, as z-scores. A line per key and a line `total` give the largest z, the number of broken deltas, and the graded measures summed over j (`bit_dev`, the sum of the squared biases of the bits; `unmixed`, the bits with a bias above 0.1; `byte_dev`, the chi-square divergence of the bytes), as the z-scores saturate for a head far from random. `--verbose` prints a line per key and delta. It runs on the CPU, by `threads` threads (default the hardware threads).

* `testu01_stest [--seed=N] [--swap] [--tests=LIST] [--scale=X] [--keylist=F] [--streams=S] [--offset=X] [--memory=MB] [--fast] [--pidfile=F] structure M`
* `testu01_stest --score=M[,M...] [--seed=N] [--tests=LIST] [--scale=X] [--keylist=F] [--streams=S] [--offset=X] [--deadline=K] [--verbose] [--log_sum] [--memory=MB] [--fast] [--pidfile=F] < structures`
* `testu01_stest --plan=plan [--seed=N] [--streams=S] [--deadline=K] [--verbose] [--log_sum] [--memory=MB] [--fast] [--pidfile=F] < structures`

  The tests of BigCrush, reimplemented on GPU after the source code of TestU01 with the parameters of their instances in BigCrush: SimpPoker, CouponCollector, Gap, MaxOft, CollisionOver, BirthdaySpacings, ClosePairs, Permutation and Run (`--tests=poker,coupon,gap,maxoft,collision,birthday,closepairs,permutation,run`), which the ARX structures of melty2 with too few steps fail systematically, and SerialOver, CollisionPermut, WeightDistrib, Savir2, GCD, HammingWeight2, HammingCorr, HammingIndep, the runs of bits, LongestHeadRun, AutoCor, SampleCorr, SampleProd, SampleMean, RandomWalk1, PeriodsInStrings, SumCollector, Fourier3, LinearComp, MatrixRank, AppearanceSpacings and LempelZiv (`serial,collpermut,weight,savir2,gcd,hamweight,hamcorr,hamindep,bitrun,longhead,autocor,samplecorr,sampleprod,samplemean,walk,periods,sumcoll,fourier,linearcomp,matrixrank,appearance,lempelziv`; see [testu01_gpu](https://github.com/grafi-tt/testu01_gpu) for the differences from TestU01). The tests are those of the library testu01_gpu, for the structure as a counter-based generator; the structure is compiled into the kernels at run time by hiprtc, and the tests take about 10 seconds of a Radeon RX 6800 for the outputs of the first `M` ops and a key, instead of about 28 minutes of a CPU core for the same tests of TestU01, so they screen structures, steps and keys quickly; the original BigCrush judges the final ones. They fail where TestU01 fails for structures near the boundary, and their p-values are uniform for a structure passing BigCrush. The key is that of `melty2_init(seed, 0, 0, 0)`, modified by `MELTY2_KEYMOD`, or by every spec of the file `keylist` (one per line, `-` for none; `keymod@streams` for a key with its own streams as `--streams`, and `...#seed` for the key of another seed) in turn in one process with `--keylist`; `--swap` swaps the halves of the counter, and `--scale` scales the sample sizes; `--memory` sets the device memory of the large tests (2048 MiB by default), beyond which they make their points again by parts, with the same results. `--fast` takes faster computations whose results may differ from those of TestU01 in rounding (the Anderson-Darling statistics of SampleProd and SampleMean summed on GPU). With `--streams=ctr:b:c`, the tests see the interleaved outputs of 2^b streams whose counters differ in the bits c and above (as with a stream number in the high bits of the counter; c must be above the bits of the stream indices, about 44), and with `--streams=key:b:w`, those of the keys differing in the low bits of the word w (related keys, which don't arise from `melty2_init`). After the tests of a key, a line starting with `summary` gives the smallest and the largest p-values and the number of them outside [0.001, 0.999]. `--offset` starts the counters of the tests at `offset` instead of 0 (a fresh sample, or the counters of the later tests of BigCrush). The second form is the score mode for searches: for every structure of stdin, the tests run quietly for the first `M` ops (or each of a list such as `15,16`), every key and both counter orders, and a line starting with `score` gives the largest z-score of the statistics (not for ClosePairs), the smallest p-value, the number of flagged ones, and the validity, the key propagation by `deadline` steps and the repetition of the structure; a line `structure<TAB>limit` stops the tests once the z-score is above `limit` (for a search rejecting the structure anyway). The third form scores the stages of the file `plan` in one process, a line `M[,M...] tests scale keylist [offset]` per stage, in their order. With `--verbose`, both print a line per key, step count and counter order before the `score` line. With `--log_sum`, the score modes also give `logsum`, the sum of log(1 + z) of the largest z-scores of every key, step count and counter order, a test failing completely counting as z = 1e6 instead of stopping the structure, and the limit applies to this sum: it ranks structures failing badly, e.g. for tuning rotations far from passing. Every test (and replication) uses a single stream of consecutive counters as in TestU01, so the p-values agree with those of TestU01 statistically, though the streams differ (see [testu01_gpu](https://github.com/grafi-tt/testu01_gpu)).

* `sa_stat.py [--verify plan] [--verify-below Z] [--verify-margin D] [--resample N] [--log | --log-sum] [--sub] [--max-sub K] [--alt N] [--chain] [--pidfile F] structure plan log`

  Simulated annealing of a structure against the statistical tests of `testu01_stest` (as its score mode), for the weaknesses that the differential metric of `sa` does not see (e.g. those of sparse keys or of counter streams): the objective is the largest z-score of the tests of the stages of `plan` (as `testu01_stest -P`), by which the walk compares a candidate with the current structure; a candidate better than the best by `plan` is also scored on the stages of `--verify` (e.g. larger samples, more keys and streams), and becomes the best only if it is better by both (the two objectives, of other samples, are never compared with each other). The Metropolis threshold is drawn first and passed to `testu01_stest`, so a failing candidate costs only its first failing tests. The moves are those of `sa` among the ops up to the smallest `M` (with `--sub`, also S, at most `K` with `--max-sub K`; with `--alt N`, the first `N` ops alternate R and A/S). For a structure failing grossly, `--log` anneals log(1 + z), `--log-sum` the sum of log(1 + z) over the keys, step counts and counter orders (`testu01_stest --log_sum`: a test failing completely counts as z = 1e6, so structures failing completely somewhere are still ranked), and `--verify-below` skips the verification of candidates far from passing; `--verify-margin D` verifies only a candidate better than the best by more than `D` by `plan`, for a noisy `plan` (a screen of smaller samples), which the near neighbours of the best pass by chance. With `--chain`, the structures are chained and the moves keep them so (see `chain.py`). With `--resample N`, the samples of `plan` move to fresh counters every `N` iterations, the current and the best structures scored again on them, so that a long walk can't fit a fixed set of samples. With `--gate M`, a candidate is first judged by `rank` (`--rank`, default `build/rank_gpu`), and rejected without the tests unless its margin is at least `M`: the differential metric as a necessary condition, the tests choosing among the structures passing it.

* `chain.py {check structure... | near [--n N] [--ops L] structure}`

  Chained structures, a constrained form for the annealing (`sa_stat.py --chain`): R and A or S alternate from an R, and, writing an op `d s` as `d <- s`, every op after `j <- i` is a link `k <- j` (the chain goes on) or a fold `j <- k`, a fold if and only if it is the last op using `k`. So the folds retire the words one by one into the output word, the last op being one of them. `check` gives the first violation of a structure; `near` the chained structures closest to one (by a beam search over the destinations and sources of its ops), as starts of the annealing. The moves of the annealing keep the kinds of the ops: a rotation amount, A <-> S, new links or folds for 1 to 3 consecutive ops, or two words exchanged from an op on, the last op recomputed as the fold of the word left.

* `rot_stat.py [--plan F] [--screen F] [--top N] [--slack X] [--gate X] [--min-gain X] [--positions LIST] [--max K] [--toggle] [--pidfile F] --log F {score structure... | random N structure | descent structure | subs structure}`

  The rotation amounts and the additions or subtractions of a structure tuned against the tests of `testu01_stest`, by the score of `doc/kernel_search.md`: the sum of log(1 + z) of the largest z-scores of every key, step count and counter order (`testu01_stest --log_sum`), lower being better, which also ranks structures failing badly. The plan of the score is by default that of the 19-step search, for a structure of `L` ops: the tests of `margin.py` at the samples of BigCrush (Permutation and Run at 4 times), the normal keys, the weak keys of 2^-32 and counter streams at `L - 2`, and the weak keys of 2^-48 and 2^-64 at `L - 1` (`a7w` scores 45.43); `--plan` gives another. `score` scores the structures, `random` `N` random rotation sets of the structure, and `descent` a coordinate descent of its rotations: every R op in turn, its other 30 amounts screened by the same plan at 1/16 of the samples (`--screen` for another), and the best `TOP` of them scored by the plan, a candidate better by `MIN_GAIN` taken, until a pass improves nothing; `subs` scores the variants of the structure with 1 to `K` of its additions turned into subtractions (default 3; with `--toggle`, of its additions and subtractions turned into the other), resuming from the log. Every scored structure is logged to the file of `--log`. See `rot_stat.py --help`.

* `margin.py [--scan] [--groups F] [--only names] structure`

  The statistical margins of a structure by `testu01_stest`, per group of keys with a target margin: by default the normal keys (3), the weak-key classes of probability 2^-32 (3), about 2^-48 (2, a sample of the kinds of `weak/gen_weak.py weak48`) and 2^-64 (1), and counter streams of several keys (3). A key fails at `M` steps if a p-value is below 1e-6 or 3 are outside [0.001, 0.999], or a test fails completely (e.g. runs out of its counters), or it has no result; the margin is the number of steps passing beyond the largest failing `M`. By default each group is tested only at `L - target` (a verdict); `--scan` finds the exact margins. A group file (lines `name target spec spec ...`) can take e.g. all 570 classes of `weak/gen_weak.py weak48`. The tests are by default SimpPoker, CouponCollector, Gap, MaxOft, CollisionOver, BirthdaySpacings and Fourier3 at the samples of BigCrush, and Permutation and Run at 4 times the samples, as their biases depend on the counter range. A test left out of the objective tends to get worse, so the objective should take every test, step count and stream setting judged. See `sa_stat.py --help`.

* `gen_arx_c.py name structure comment`

  The C source of the structure as a counter-based generator, `uint32_t melty2_name(const uint32_t k[6], uint64_t ctr)`, with the structure and the op of every statement in comments; those of the leading candidates of the search are in [../doc/searched_kernels/](../doc/searched_kernels).

* `build/TOOL [flags] [args...]` (`generate`, `bcsub`, `practrand`, `hwd32`; `MELTY2_VERIFY`, `MELTY2_VERIFY_BCSUB`, `MELTY2_VERIFY_PRACTRAND`, `MELTY2_VERIFY_HWD`)

  The tools on the output stream of a structure, given by their common flags ([verify/dynrng_stream.h](verify/dynrng_stream.h)):

  * `--structure=S`: the ops themselves, a name `kXxx` of [arx.h](arx.h) (e.g. `kMelty2`, the kernel of melty2 0.1, or `kMelty2Dev20`), or `@FILE`, the ops in `FILE` (separated by `;` or lines, `#` starting a comment); `kMelty2` by default.
  * `--m=M`: the first `M` ops of the structure (all of them by default).
  * `--seed=N`: the key of `melty2_init(N, 0, 0, 0)` (0 by default), modified by the environment variable `MELTY2_KEYMOD`.
  * `--swap`: the halves of the counter swapped (the upper 32bit incrementing first).
  * `--pair=C:MASK`: the outputs of two keys combined by `C`, `xor`, `interleave` or `sub` (the outputs of the two at the same counter xored, in turn, or subtracted): the key above and that of `N + 0x10000` sharing the words in `MASK` with it (bit i set: word i shared), as related keys arise when seeds share parts.
  * `--streams=ctr:b:c`: the interleaved outputs of 2^b streams (b <= 12) whose counters differ in the bits c and above, as `testu01_stest --streams`.

  The structure is compiled at run time by [verify/dynrng.h](verify/dynrng.h): its ops as straight-line C++ code over 64 counters, which the compiler vectorizes, compiled by the C++ compiler of the build (with `-O3 -march=native` by `MELTY2_SEARCH_NATIVE`) into a shared object and loaded, as fast as code compiled in (generate makes about 5 GB/s on a core of Ryzen 9 9950X). The shared objects are cached in `build/verify_cache/` by the hash of their source and the compiler, so a structure is compiled once (in a fraction of a second); the environment variables `MELTY2_VERIFY_CXX`, `MELTY2_VERIFY_CXXFLAGS` and `MELTY2_VERIFY_CACHE` replace the compiler, its flags and the cache. The outputs are checked against `arx::eval` when loaded. The tests (all but `generate`) print the stream to stderr first.

  * `generate [flags]`: the output stream to stdout, as 32bit words, e.g. for another test reading them.
  * `bcsub [--battery=small|crush|big] [flags] [tests...]`: selected tests of BigCrush (by the numbers of `bbattery_RepeatBigCrush`, a default subset if none), or the whole SmallCrush, Crush or BigCrush with `--battery`.
  * `practrand [flags] [-- RNG_test options...]`: PractRand, `RNG_test stdin32` run by the tool with the stream written to its stdin, by default with `-tlmin 512MB -tlmax 64GB -tlfail` (the reports at 512MB, 1GB, ..., 64GB, stopping at a failure); `--rng_test` gives another `RNG_test`.
  * `hwd32 [flags] [-- hwd options...]`: the Hamming-weight dependency test, with the stream made in the process (about 3.6 GB/s on a core of Ryzen 9 9950X), and the options of `hwd.c`, e.g. `-- 1e14 --progress --low-pv=1e-20` (up to 10^14 bytes, the p-values as they go, stopping below 1e-20).

  The options of `RNG_test` and `hwd.c` follow `--`, which ends the flags of the tools.

## Example

```sh
cmake -B build -DMELTY2_SEARCH_GPU=ON -DMELTY2_VERIFY_PRACTRAND=ON && cmake --build build
build/check
build/prof_gpu "$(sed -n 's/^gr10_4: //p' candidates.txt)" 10 20 16 4194304
build/weakkeys_gpu --nbase=8 "$(sed -n 's/^gr10_4: //p' candidates.txt)" 15 20 4194304 weak/weak32.lst
MELTY2_KEYMOD='4=z,5=z' build/practrand --structure="$(sed -n 's/^gr10_4: //p' candidates.txt)" --m=20 --seed=1 -- -tlmax 64GB
```
