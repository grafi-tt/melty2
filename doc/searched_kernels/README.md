# Kernels of the search

The structures that were the leading candidates at some point of the search of the melty2 kernel ([kernel_search.md](../kernel_search.md)), from the original 22-step kernel to the 19-step kernels of melty2 0.1 (`a7w`) and melty2 0.2 (`hyb7595`). Each `NAME.c` is the C source of the structure as a counter-based generator, `uint32_t melty2_NAME(const uint32_t k[6], uint64_t ctr)`, with the structure in the notation of the search in its comment and every op beside its statement. They are made by [search/gen_arx_c.py](../../search/gen_arx_c.py), e.g.

```sh
python3 search/gen_arx_c.py a7w "R1 3 7;S2 1;R3 2 18;X1 3;R4 1 4;A3 4;R5 3 16;S0 5;R0 3 19;A1 0;R2 0 26;A0 2;R3 0 10;R0 3 29;R1 0 19;S0 1;R0 2 24;R0 3 23;A0 1" "the kernel of melty2 0.1 ..." > doc/searched_kernels/a7w.c
```

and they compute the same outputs as `arx::eval` of [search/arx.h](../../search/arx.h) (checked for 10^6 random keys and counters each), and `hyb7595` as `melty2_gen` of the library.

The notation: after the counter injection `v0 ^= lo; v1 += hi; v2 ^= hi; v3 += lo`, the ops `A d s` (`v[d] += v[s]`), `S d s` (`v[d] -= v[s]`), `X d s` (`v[d] ^= v[s]`) and `R d s r` (`v[d] = rotl(v[d] ^ v[s], r)`) are applied in order, and the output is the word written by the last op. The prefix of `M` ops is the kernel reduced to `M` steps.

## Kernels

The instructions include the counter injection, with a rotation instruction (or without, a rotation taking 3 instructions); the critical path is counted in the instructions with a rotation instruction.

| Name | Steps | Key | Instructions | Critical path | Origin | Verdict |
|---|---|---|---|---|---|---|
| [orig22](orig22.c) | 22 | 192bit | 37 / 59 | 34 | designed by the author, with the rotation amounts of Salsa20 and ChaCha | the start of the searches |
| [gr10_4](gr10_4.c) | 20 | 192bit | 34 / 54 | 31 | annealing of the differential metric from `orig22` (`sa_gpu 20 504 3000 ORIG22`) | the kernel of the development versions before 0.1 |
| [gr10_3](gr10_3.c) | 20 | 192bit | 34 / 54 | 31 | as `gr10_4`, seed 503 | rejected: an all-one `v[4]` fails CollisionOver of BigCrush |
| [e3_r1_1](e3_r1_1.c) | 20 | 160bit | 34 / 54 | 28 | a 17-step core of five words, extended by 3 ops | rejected: metric margin 2 |
| [e3_r1_s102](e3_r1_s102.c) | 20 | 160bit | 34 / 54 | 28 | another extension of the same core | rejected: metric margin 2 |
| [s801](s801.c) | 18 | 192bit | 32 / 52 | 28 | annealing of the differential metric, 18 steps | out: counter streams fail at 15 steps |
| [or_s806](or_s806.c) | 18 | 192bit | 31 / 49 | 28 | as `s801`, from `orig22` | out: counter streams fail at 15 steps (the strongest by the metric, margin 4 to 5) |
| [s805](s805.c) | 18 | 192bit | 32 / 52 | 29 | as `s801` | out: Permutation fails at 15 steps for a sparse `v[3]` and for normal keys of some seeds (the lead of the 18-step searches) |
| [s10b](s10b.c) | 18 | 192bit | 33 / 55 | 30 | `s805` annealed against the GPU tests (`sa_stat.py`) | out: SimpPoker fails on counter streams at 15 steps |
| [s805d](s805d.c) | 18 | 192bit | 32 / 52 | 29 | `s805` with the rotations tuned by a coordinate descent of the GPU tests | out: fails completely at 15 steps |
| [s805s](s805s.c) | 18 | 192bit | 33 / 55 | 30 | `s805d` annealed against the GPU tests with subtractions | out: fails completely at 15 steps |
| [tx7](tx7.c) | 18 | 192bit | 32 / 52 | 29 | the user's `u22tx` (from `u22v`: the tail of `s805`, and `v[1]` updated in place of `v[0]` at the ops 8 and 9, imitating `s805`), a subtraction at op 8, rotations tuned | out: fails completely at 15 steps |
| [u22v1](u22v1.c) | 19 | 192bit | 33 / 53 | 29 | the user's 19-op kernel `u22v` (the order of dependencies of the first 12 ops of `orig22`, with `v[2] += v[4]` in place of `v[4] += v[2]` at op 8), the rotations tuned by a coordinate descent of the GPU tests | out: score 98.98, against 50.96 of `u22a` and 45.32 of `a7w` (see below) |
| [u22a](u22a.c) | 19 | 192bit | 33 / 53 | 29 | the user's 19-op kernel (`u19`) annealed against the GPU tests | out: two words of weight 2 (2^-46) fail at 17 steps |
| [a7](a7.c) | 19 | 192bit | 33 / 53 | 29 | `u22a` with the ops 8, 14 and 16 flipped between addition and subtraction, rotations tuned | out: a zero `v[5]` fails at 16 steps |
| [a7w21](a7w21.c) | 19 | 192bit | 34 / 56 | 30 | `a7w` with the rotation of op 1 changed to 21 by a descent of the score | out: a zero `v[0]` and counter streams fail at 16 steps |
| [a7w](a7w.c) | 19 | 192bit | 34 / 56 | 30 | `a7` annealed against the GPU tests including a zero `v[5]` at 16 steps | **the kernel of melty2 0.1** |
| [g1e6618](g1e6618.c) | 19 | 192bit | 33 / 53 | 30 | a chained structure annealed against the GPU tests with the differential metric as a cut (`sa_stat.py --chain --gate 6`), from a chained neighbour of the user's `au64a` | out: counter streams fail at 16 steps (Run) |
| [g2e6784](g2e6784.c) | 19 | 192bit | 33 / 53 | 30 | as `g1e6618`, from a chained neighbour of `a7w` | out: weak keys of 2^-48 fail at 17 steps (Run) |
| [hyb7595](hyb7595.c) | 19 | 192bit | 33 / 53 | 30 | the first 8 ops of `g1e6618` and the last 11 of `g2e6784`, words relabeled | **the kernel of melty2 0.2** |

The rotation amounts of `orig22` are borrowed from Daniel J. Bernstein's [Salsa20](https://cr.yp.to/snuffle.html) (7, 9, 13, 18) and [ChaCha](https://cr.yp.to/chacha.html) (16, 12, 8, 7) stream ciphers.

## Statistical margins

The margins of the candidates of the last stage by `search/margin.py` (the GPU tests of BigCrush at its sample sizes, Permutation and Run at 4 times; a key fails if a p-value is below 1e-6, 3 are outside [0.001, 0.999], or a test fails completely), in steps removable from the end with the tests still passing: "≥ n" passes at the target `n`, and "n" fails at the next step.

| Name | Steps | Normal keys (target 3) | Weak keys 2^-32 (3) | 2^-48 (2) | 2^-64 (1) | Counter streams (3) |
|---|---|---|---|---|---|---|
| `s805` | 18 | 2 | 2 | – | ≥ 1 | 2 |
| `s805d` | 18 | 2 | 2 (`5=z`, `3=r0:1`) | ≥ 2 | ≥ 1 | 2 |
| `s805s` | 18 | 2 | 2 (`5=z`) | ≥ 2 | ≥ 1 | 2 |
| `tx7` | 18 | 2 | 2 (`1=n2`) | ≥ 2 | ≥ 1 | 2 |
| `u22a` | 19 | ≥ 3 | ≥ 3 | 1 (`4=h0x00010001,5=h0x80000001`) | ≥ 1 | ≥ 3 |
| `a7` | 19 | ≥ 3 | 2 (`5=z`) | ≥ 2 | ≥ 1 | ≥ 3 |
| `a7w21` | 19 | ≥ 3 | 2 (`0=z`) | ≥ 2 | ≥ 1 | 2 (`ctr:4:56`) |
| `a7w` | 19 | ≥ 3 | ≥ 3 | ≥ 2 | ≥ 1 | ≥ 3 |
| `g1e6618` | 19 | ≥ 3 | ≥ 3 | ≥ 2 (1 at the offset 2^40: `5=z,4=a0x0000ffff`) | ≥ 1 | 2 (`ctr:4:56`, `ctr:1:63`) |
| `g2e6784` | 19 | ≥ 3 | ≥ 3 | 1 (`3=b31,4=a0x0000ffff`) | ≥ 1 (0 at the offset 2^40: `4=z,5=z`) | ≥ 3 |
| `hyb7595` | 19 | ≥ 3 | ≥ 3 | ≥ 2 | ≥ 1 | ≥ 3 |

The score is the sum of `log(1 + z)` of the largest z-scores of the GPU tests over the keys (normal keys, weak keys and counter streams), the steps (17 and 18) and the counter orders, at the sample sizes of BigCrush (`testu01_stest --log_sum`): the lower, the better, and a structure scoring 51 (that of `u22a`) or more was rejected without measuring its margins.

The keys in parentheses are those failing (see [search/keymod.h](../../search/keymod.h): e.g. `5=z` a zero `v[5]`, `1=n2` `v[1] = -v[2]`, `3=r0:1` `v[3]` a rotation of `v[0]`). The margins of `a7w` and `hyb7595` are the same at the counter offsets 0, 2^40 and 3 × 2^40, and TestU01 BigCrush on the CPU confirms those of `hyb7595`: see [bigcrush_result](../../statistical_results/bigcrush_result) (those of `a7w` are in the history of the repository before melty2 0.2). The scores of `g1e6618`, `g2e6784` and `hyb7595` are not comparable with those above: they are by the plans of [kernel_search.md](../kernel_search.md) with 16 steps (66.18 and 67.84; `a7w` 70.24) and with the Run test added (75.95 of `hyb7595`, against 82.78 of `g1e6618`).
