# TestU01 BigCrush results

Outputs of TestU01 1.2.3 BigCrush (160 statistics each) for the kernel of melty2 0.1 (19 steps). No test fails in any run; the p-values outside [0.001, 0.999] are listed below, and they are as many as expected by chance, with no test repeated across seeds or counter orders.

## The kernel (19 steps)

[default/](default) and [swap32_ctr/](swap32_ctr): the key of `melty2_init(SEED, 0, 0, 0)` for SEED = 0 to 15 (`seedNN.txt`), the counters 0, 1, 2, ... in the default counter order and with the lower and upper 32bit of the counter swapped (the upper 32bit incrementing first). 12 of the 5120 p-values are outside [0.001, 0.999] (about 10 expected).

| Seed | Default counter order | Halves swapped |
|---|---|---|
| 5 | | MaxOft, t = 16: 1.1e-4 |
| 6 | CollisionOver, t = 21: 0.9993 | |
| 7 | | MatrixRank, L=1000, r=26: 0.9993; RandomWalk1 J (L=10000, r=15): 8.8e-4; Run of bits, r = 27: 6.0e-4 |
| 8 | RandomWalk1 R (L=10000, r=15): 0.9991 | CollisionOver, t = 21: 3.2e-5 |
| 9 | | HammingIndep, L=300, r=26: 5.3e-4 |
| 10 | CollisionOver, t = 21: 4.1e-4 | RandomWalk1 H (L=1000, r=20): 0.9994 |
| 14 | Gap, r = 25: 1.3e-5 | |
| 15 | HammingIndep, L=1200, r=0: 3.4e-4 | |

All the other runs pass every test.

## Reduced steps, weak keys and streams

The first 16 to 18 steps of the kernel, for the key of `melty2_init(1, 0, 0, 0)`, modified for the weak keys. They show the margin of the kernel: random keys, interleaved streams and the weak keys of probability about 2^-32 (a word zero, or a word equal to the negation of another) pass at 16 steps, 3 steps before the output; those fixing about 48 bits pass at 17 steps, and those fixing 64 bits at 17 or 18 steps. 9 of the 3360 p-values are outside [0.001, 0.999] (about 7 expected).

| File | Steps | Key | Counter order | p-values outside [0.001, 0.999] |
|---|---|---|---|---|
| [reduced_steps/16steps_default.txt](reduced_steps/16steps_default.txt) | 16 | as derived | default | |
| [reduced_steps/16steps_swap32_ctr.txt](reduced_steps/16steps_swap32_ctr.txt) | 16 | as derived | halves swapped | |
| [weak_keys/16steps_k3zero_default.txt](weak_keys/16steps_k3zero_default.txt) | 16 | `v[3]` = 0 | default | |
| [weak_keys/16steps_k3zero_swap32_ctr.txt](weak_keys/16steps_k3zero_swap32_ctr.txt) | 16 | `v[3]` = 0 | halves swapped | |
| [weak_keys/16steps_k3neg0_default.txt](weak_keys/16steps_k3neg0_default.txt) | 16 | `v[3]` = -`v[0]` | default | AutoCor, d=3, r=0: 0.9998 |
| [weak_keys/16steps_k1neg2_swap32_ctr.txt](weak_keys/16steps_k1neg2_swap32_ctr.txt) | 16 | `v[1]` = -`v[2]` | halves swapped | |
| [weak_keys/16steps_k1zero_swap32_ctr.txt](weak_keys/16steps_k1zero_swap32_ctr.txt) | 16 | `v[1]` = 0 | halves swapped | |
| [weak_keys/16steps_k5zero_swap32_ctr.txt](weak_keys/16steps_k5zero_swap32_ctr.txt) | 16 | `v[5]` = 0 | halves swapped | ClosePairs mNP2, t = 9: 1.5e-4; SampleCorr, k = 1: 5.7e-4 |
| [weak_keys/17steps_k1eq0_k3low16_default.txt](weak_keys/17steps_k1eq0_k3low16_default.txt) | 17 | `v[1]` = `v[0]`, upper half of `v[3]` zero | default | WeightDistrib, r = 0: 2.3e-4 |
| [weak_keys/17steps_k3bit31_k4low16_swap32_ctr.txt](weak_keys/17steps_k3bit31_k4low16_swap32_ctr.txt) | 17 | `v[3]` = 2^31, upper half of `v[4]` zero | halves swapped | Run of bits, r = 27: 0.9992 |
| [weak_keys/17steps_k4w2_k5w2_swap32_ctr.txt](weak_keys/17steps_k4w2_k5w2_swap32_ctr.txt) | 17 | `v[4]` = 0x00010001, `v[5]` = 0x80000001 | halves swapped | SimpPoker, r = 0: 9.6e-4; MaxOft, t = 16: 5.9e-4 |
| [weak_keys/18steps_k4k5zero_default.txt](weak_keys/18steps_k4k5zero_default.txt) | 18 | `v[4]` = `v[5]` = 0 | default | |
| [weak_keys/18steps_k4k5zero_swap32_ctr.txt](weak_keys/18steps_k4k5zero_swap32_ctr.txt) | 18 | `v[4]` = `v[5]` = 0 | halves swapped | |
| [streams/16steps_ctr1_63_default.txt](streams/16steps_ctr1_63_default.txt) | 16 | as derived, 2 streams (bit 63) | default | |
| [streams/16steps_ctr1_63_swap32_ctr.txt](streams/16steps_ctr1_63_swap32_ctr.txt) | 16 | as derived, 2 streams (bit 63) | halves swapped | |
| [streams/16steps_ctr4_48_default.txt](streams/16steps_ctr4_48_default.txt) | 16 | as derived, 16 streams (bits 48 to 51) | default | |
| [streams/16steps_ctr4_48_swap32_ctr.txt](streams/16steps_ctr4_48_swap32_ctr.txt) | 16 | as derived, 16 streams (bits 48 to 51) | halves swapped | |
| [streams/16steps_ctr4_56_default.txt](streams/16steps_ctr4_56_default.txt) | 16 | as derived, 16 streams (bits 56 to 59) | default | |
| [streams/16steps_ctr4_56_swap32_ctr.txt](streams/16steps_ctr4_56_swap32_ctr.txt) | 16 | as derived, 16 streams (bits 56 to 59) | halves swapped | |
| [streams/16steps_ctr8_48_default.txt](streams/16steps_ctr8_48_default.txt) | 16 | as derived, 256 streams (bits 48 to 55) | default | ClosePairs mNP, t = 9: 0.9996 |
| [streams/16steps_ctr8_48_swap32_ctr.txt](streams/16steps_ctr8_48_swap32_ctr.txt) | 16 | as derived, 256 streams (bits 48 to 55) | halves swapped | RandomWalk1 J (L=50, r=0): 1 - 1.0e-4 |

The streams are those of `--streams=ctr:b:c`: the outputs of 2^b streams interleaved, the stream s at its index i taking the counter i + (s << c), as with a stream number in the high bits of the counter.

## How they were made

The tools are in [search/](../../search). The outputs were made by

```sh
MELTY2_KEYMOD=MOD search/build/bcsub --battery=big --structure=kMelty2 --m=M --seed=SEED [--swap] [--streams=ctr:b:c]
```

(`bcsub` built by `MELTY2_VERIFY_BCSUB`; `kMelty2` the structure of the kernel, `R1 3 7;S2 1;R3 2 18;X1 3;R4 1 4;A3 4;R5 3 16;S0 5;R0 3 19;A1 0;R2 0 26;A0 2;R3 0 10;R0 3 29;R1 0 19;S0 1;R0 2 24;R0 3 23;A0 1`) with M = 19 (the kernel) or 16 to 18, MOD the key modification (see [search/keymod.hpp](../../search/keymod.hpp); e.g. `3=z`, `3=n0`, `1=e0,3=a0x0000ffff`, `4=z,5=z`), and `--swap` for the halves of the counter swapped. For M = 19, the outputs are those of the library (`search/build/check` checks the kernel against the structure). The results of the 20-step kernel of the development versions are in the history of the repository before melty2 0.1.
