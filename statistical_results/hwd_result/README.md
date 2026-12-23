# Hamming-weight dependency test results

Outputs of the [Hamming-weight dependency test](https://prng.di.unimi.it/hwd.php) (32bit words, up to 10^14 bytes, stopping at a p-value below 10^-20) for the kernel of melty2 0.2 (19 steps) and its first steps. The keys are those of `melty2_init(seed, 0, 0, 0)`, and some of them are modified to have structure. The p-value of a file is the smallest one of the test up to its end (the last one printed). The first line of each file is the structure, the step count, the seed and the key modification, as given to the tool.

| File | Steps | Seed | Key | Counter order | p-value |
|---|---|---|---|---|---|
| [default.txt](default.txt) | 19 | 1 | as derived | default | 0.847 |
| [swap32_ctr.txt](swap32_ctr.txt) | 19 | 1 | as derived | halves swapped | 0.425 |
| [k4b21_default.txt](k4b21_default.txt) | 19 | 1 | `v[4]` = 2^21 | default | 0.576 |
| [k4b21_swap32_ctr.txt](k4b21_swap32_ctr.txt) | 19 | 1 | `v[4]` = 2^21 | halves swapped | 0.103 |
| [k0r2r18_default.txt](k0r2r18_default.txt) | 19 | 1 | `v[0]` = `rotl(v[2], 18)` | default | 0.794 |
| [k0r2r18_swap32_ctr.txt](k0r2r18_swap32_ctr.txt) | 19 | 1 | `v[0]` = `rotl(v[2], 18)` | halves swapped | 0.388 |
| [k3zero_default.txt](k3zero_default.txt) | 19 | 1 | `v[3]` = 0 | default | 0.464 |
| [k3zero_k5low16_default.txt](k3zero_k5low16_default.txt) | 19 | 1 | `v[3]` = 0, upper half of `v[5]` zero | default | 0.862 |
| [k3zero_k5low16_swap32_ctr.txt](k3zero_k5low16_swap32_ctr.txt) | 19 | 1 | `v[3]` = 0, upper half of `v[5]` zero | halves swapped | 0.381 |
| [k3zero_k1low16_swap32_ctr.txt](k3zero_k1low16_swap32_ctr.txt) | 19 | 1 | `v[3]` = 0, upper half of `v[1]` zero | halves swapped | 0.958 |
| [k0zero_k5bit31_default.txt](k0zero_k5bit31_default.txt) | 19 | 1 | `v[0]` = 0, `v[5]` = 2^31 | default | 0.587 |
| [k0zero_k5bit31_swap32_ctr.txt](k0zero_k5bit31_swap32_ctr.txt) | 19 | 1 | `v[0]` = 0, `v[5]` = 2^31 | halves swapped | 0.488 |
| [k4k5zero_default.txt](k4k5zero_default.txt) | 19 | 1 | `v[4]` = `v[5]` = 0 | default | 0.781 |
| [ctr1_63_default.txt](ctr1_63_default.txt) | 19 | 1 | as derived, 2 streams (bit 63) | default | 0.222 |
| [18steps_default.txt](18steps_default.txt) | 18 | 1 | as derived | default | 0.456 |
| [18steps_swap32_ctr.txt](18steps_swap32_ctr.txt) | 18 | 1 | as derived | halves swapped | 0.0498 |
| [18steps_k0zero_k5bit31_default.txt](18steps_k0zero_k5bit31_default.txt) | 18 | 1 | `v[0]` = 0, `v[5]` = 2^31 | default | 0.782 |
| [18steps_k0zero_k5bit31_swap32_ctr.txt](18steps_k0zero_k5bit31_swap32_ctr.txt) | 18 | 1 | `v[0]` = 0, `v[5]` = 2^31 | halves swapped | 0.43 |
| [17steps_default.txt](17steps_default.txt) | 17 | 1 | as derived | default | 0.993 |
| [17steps_swap32_ctr.txt](17steps_swap32_ctr.txt) | 17 | 1 | as derived | halves swapped | 0.589 |
| [17steps_k3zero_k5low16_default.txt](17steps_k3zero_k5low16_default.txt) | 17 | 1 | `v[3]` = 0, upper half of `v[5]` zero | default | 0.357 |
| [16steps_default.txt](16steps_default.txt) | 16 | 1 | as derived | default | 0.209 |
| [16steps_swap32_ctr.txt](16steps_swap32_ctr.txt) | 16 | 1 | as derived | halves swapped | 0.488 |
| [16steps_k4b21_default.txt](16steps_k4b21_default.txt) | 16 | 1 | `v[4]` = 2^21 | default | 0.368 |
| [16steps_k0r2r18_swap32_ctr.txt](16steps_k0r2r18_swap32_ctr.txt) | 16 | 1 | `v[0]` = `rotl(v[2], 18)` | halves swapped | 0.0142 |
| [16steps_k2b19_swap32_ctr.txt](16steps_k2b19_swap32_ctr.txt) | 16 | 1 | `v[2]` = 2^19 | halves swapped | 0.232 |

Every run passes up to 10^14 bytes. The weak keys are those of the BigCrush tests of [bigcrush_result](../bigcrush_result) (chosen there by the tests of BigCrush on GPU among all the weak keys of their probabilities): `v[4]` = 2^21 and `v[0]` = `rotl(v[2], 18)` (probability about 2^-32), `v[3]` = 0 with the upper half of `v[5]` zero (2^-48), and `v[0]` = 0 with `v[5]` = 2^31 (2^-64), tested at 19 steps in both counter orders and at the step counts of their targets (16, 17 and 18 steps); `v[3]` = 0, `v[3]` = 0 with the upper half of `v[1]` zero, and `v[4]` = `v[5]` = 0 are the zero words of the corresponding probabilities.

Unlike the kernel of melty2 0.1, whose p-values went below 10^-4 within 10^14 bytes at 16, 17 and 18 steps (and 17 steps failed), the kernel passes at 16, 17 and 18 steps as well. Its last three ops (`R5 2 31;A5 0;R5 2 6`) take into the output word `v[5]` the words `v[2]` and `v[0]`, last written by the 16th and the 13th ops, while the 17th and the 18th ops of the kernel of melty2 0.1 took in the words last written by the 11th and the 13th ops.

The tools are in [search/](../../search) (`hwd32` by `MELTY2_VERIFY_HWD`). The outputs were made by

```sh
cmake -S search -B search/build -DMELTY2_VERIFY_HWD=ON
cmake --build search/build --target hwd32
MELTY2_KEYMOD=MOD search/build/hwd32 --structure=kMelty2 --m=M --seed=SEED [--swap] [--streams=ctr:1:63] -- 1e14 --progress --low-pv=1e-20
```

with M = 19, 18, 17 or 16, MOD the key modification (see [search/keymod.h](../../search/keymod.h); e.g. `4=b21`, `0=r2:18`, `3=z,5=a0x0000ffff`, `0=z,5=b31`), `--swap` for the halves of the counter swapped, and `--streams=ctr:1:63` for 2 streams interleaved (see [bigcrush_result](../bigcrush_result)). The results of the kernel of melty2 0.1 and of the 20-step kernel of the development versions are in the history of the repository before melty2 0.2.
