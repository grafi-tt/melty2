# TestU01 BigCrush results

Outputs of TestU01 1.2.3 BigCrush (160 statistics each) for the kernel of melty2 0.2 (19 steps). No test fails in any run; the p-values outside [0.001, 0.999] are listed below, and they are as many as expected by chance, with no statistic repeated across seeds or counter orders. The first line of each file is the structure, the step count, the seed and the key modification, as given to the tool.

## The kernel (19 steps)

[default/](default) and [swap32_ctr/](swap32_ctr): the key of `melty2_init(SEED, 0, 0, 0)` for SEED = 0 to 15 (`seedNN.txt`), the counters 0, 1, 2, ... in the default counter order and with the lower and upper 32bit of the counter swapped (the upper 32bit incrementing first). 14 of the 5120 p-values are outside [0.001, 0.999] (about 10 expected).

| Seed | Default counter order | Halves swapped |
|---|---|---|
| 0 | MaxOft, t = 32: 0.9994 | CollisionOver, t = 21: 7.2e-4; ClosePairs mNP2S, t = 9: 1 - 9.4e-5 |
| 3 | HammingIndep, L=30, r=0: 0.9995 | Permutation, t = 5: 0.9991 |
| 4 | BirthdaySpacings, t = 3: 7.1e-4 | |
| 5 | RandomWalk1 R (L=10000, r=0): 5.4e-4 | AutoCor, d=1, r=0: 1.1e-4 |
| 9 | | ClosePairs mNP2, t = 16: 9.7e-4 |
| 11 | SimpPoker, r = 0: 0.9997 | |
| 12 | | GCD: 0.9998 |
| 14 | RandomWalk1 M (L=10000, r=0): 0.9995 | |
| 15 | | ClosePairs mNP, t = 3: 0.9991; RandomWalk1 C (L=10000, r=15): 9.7e-4 |

All the other runs pass every test.

## Reduced steps, weak keys and streams

The first 16 to 18 steps of the kernel, for the key of `melty2_init(1, 0, 0, 0)`, modified for the weak keys. They show the margin of the kernel: random keys, interleaved streams and the weak keys of probability about 2^-32 (a word of Hamming weight 1, or a word equal to a rotation of another) pass at 16 steps, 3 steps before the output; those fixing about 48 bits pass at 17 steps, and those fixing 64 bits at 18 steps. 7 of the 3360 p-values are outside [0.001, 0.999] (about 7 expected).

The weak keys were chosen by the tests of [search/](../../search) (`margin.py`, the tests of BigCrush on GPU) at the step count of their target: all the weak keys of each probability were tested in both counter orders (714 keys of about 2^-32 at 16 steps, 564 of about 2^-48 at 17 steps and 45 of about 2^-64 at 18 steps), the 25 keys of the smallest p-values were tested again at the counter offsets 2^40 and 3 × 2^40, and those of the smallest products of the p-values at the three offsets are used here, each in the counter order of its smallest p-value (the key of 2^-64 in both).

| File | Steps | Key | Counter order | p-values outside [0.001, 0.999] |
|---|---|---|---|---|
| [reduced_steps/16steps_default.txt](reduced_steps/16steps_default.txt) | 16 | as derived | default | |
| [reduced_steps/16steps_swap32_ctr.txt](reduced_steps/16steps_swap32_ctr.txt) | 16 | as derived | halves swapped | |
| [weak_keys/16steps_k4b21_default.txt](weak_keys/16steps_k4b21_default.txt) | 16 | `v[4]` = 2^21 | default | |
| [weak_keys/16steps_k0r2r18_swap32_ctr.txt](weak_keys/16steps_k0r2r18_swap32_ctr.txt) | 16 | `v[0]` = `rotl(v[2], 18)` | halves swapped | |
| [weak_keys/16steps_k2b19_swap32_ctr.txt](weak_keys/16steps_k2b19_swap32_ctr.txt) | 16 | `v[2]` = 2^19 | halves swapped | |
| [weak_keys/16steps_k4b4_default.txt](weak_keys/16steps_k4b4_default.txt) | 16 | `v[4]` = 2^4 | default | |
| [weak_keys/16steps_k4b8_swap32_ctr.txt](weak_keys/16steps_k4b8_swap32_ctr.txt) | 16 | `v[4]` = 2^8 | halves swapped | |
| [weak_keys/16steps_k2b15_swap32_ctr.txt](weak_keys/16steps_k2b15_swap32_ctr.txt) | 16 | `v[2]` = 2^15 | halves swapped | LempelZiv, r = 0: 6.5e-4 |
| [weak_keys/17steps_k3zero_k5low16_default.txt](weak_keys/17steps_k3zero_k5low16_default.txt) | 17 | `v[3]` = 0, upper half of `v[5]` zero | default | WeightDistrib, r = 0: 0.9998 |
| [weak_keys/17steps_k3e4x_k2e1x_default.txt](weak_keys/17steps_k3e4x_k2e1x_default.txt) | 17 | `v[3]` = `v[4]` ^ 2^26, `v[2]` = `v[1]` ^ 2^10 | default | CollisionOver, t = 14: 0.9998 |
| [weak_keys/17steps_k5ones_k3high16q_default.txt](weak_keys/17steps_k5ones_k3high16q_default.txt) | 17 | `v[5]` = 0xffffffff, upper half of `v[3]` all one | default | |
| [weak_keys/18steps_k0zero_k5bit31_default.txt](weak_keys/18steps_k0zero_k5bit31_default.txt) | 18 | `v[0]` = 0, `v[5]` = 2^31 | default | ClosePairs NJumps, t = 5: 2.0e-4 |
| [weak_keys/18steps_k0zero_k5bit31_swap32_ctr.txt](weak_keys/18steps_k0zero_k5bit31_swap32_ctr.txt) | 18 | `v[0]` = 0, `v[5]` = 2^31 | halves swapped | |
| [streams/16steps_ctr1_63_default.txt](streams/16steps_ctr1_63_default.txt) | 16 | as derived, 2 streams (bit 63) | default | Permutation, t = 10: 0.9995 |
| [streams/16steps_ctr1_63_swap32_ctr.txt](streams/16steps_ctr1_63_swap32_ctr.txt) | 16 | as derived, 2 streams (bit 63) | halves swapped | |
| [streams/16steps_ctr4_48_default.txt](streams/16steps_ctr4_48_default.txt) | 16 | as derived, 16 streams (bits 48 to 51) | default | BirthdaySpacings, t = 16: 0.9998 |
| [streams/16steps_ctr4_48_swap32_ctr.txt](streams/16steps_ctr4_48_swap32_ctr.txt) | 16 | as derived, 16 streams (bits 48 to 51) | halves swapped | |
| [streams/16steps_ctr4_56_default.txt](streams/16steps_ctr4_56_default.txt) | 16 | as derived, 16 streams (bits 56 to 59) | default | PeriodsInStrings, r = 20: 7.6e-5 |
| [streams/16steps_ctr4_56_swap32_ctr.txt](streams/16steps_ctr4_56_swap32_ctr.txt) | 16 | as derived, 16 streams (bits 56 to 59) | halves swapped | |
| [streams/16steps_ctr8_48_default.txt](streams/16steps_ctr8_48_default.txt) | 16 | as derived, 256 streams (bits 48 to 55) | default | |
| [streams/16steps_ctr8_48_swap32_ctr.txt](streams/16steps_ctr8_48_swap32_ctr.txt) | 16 | as derived, 256 streams (bits 48 to 55) | halves swapped | |

The streams are those of `--streams=ctr:b:c`: the outputs of 2^b streams interleaved, the stream s at its index i taking the counter i + (s << c), as with a stream number in the high bits of the counter.

## How they were made

The tools are in [search/](../../search). The outputs were made by

```sh
MELTY2_KEYMOD=MOD search/build/bcsub --battery=big --structure=kMelty2 --m=M --seed=SEED [--swap] [--streams=ctr:b:c]
```

(`bcsub` built by `MELTY2_VERIFY_BCSUB`; `kMelty2` the structure of the kernel, `R2 3 6;S1 2;R0 1 19;A1 0;R3 1 22;S1 3;R5 1 11;A4 5;R4 1 19;S4 3;R5 4 25;S4 5;R0 4 16;S4 0;R2 4 11;S2 4;R5 2 31;A5 0;R5 2 6`) with M = 19 (the kernel) or 16 to 18, MOD the key modification (see [search/keymod.h](../../search/keymod.h); e.g. `4=b21`, `0=r2:18`, `3=z,5=a0x0000ffff`, `0=z,5=b31`), and `--swap` for the halves of the counter swapped. For M = 19, the outputs are those of the library (`search/build/check` checks the kernel against the structure). The results of the kernel of melty2 0.1 and of the 20-step kernel of the development versions are in the history of the repository before melty2 0.2.
