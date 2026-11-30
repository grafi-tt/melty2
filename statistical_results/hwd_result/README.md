# Hamming-weight dependency test results

Outputs of the [Hamming-weight dependency test](https://prng.di.unimi.it/hwd.php) (32bit words, up to 10^14 bytes, stopping at a p-value below 10^-20) for the kernel of melty2 0.1 (19 steps) and its first steps. The keys are those of `melty2_init(seed, 0, 0, 0)`, and some of them are modified to have structure. The p-value of a file is the smallest one of the test up to its end (the last one printed).

| File | Steps | Seed | Key | Counter order | p-value |
|---|---|---|---|---|---|
| [default.txt](default.txt) | 19 | 1 | as derived | default | 0.0623 |
| [swap32_ctr.txt](swap32_ctr.txt) | 19 | 1 | as derived | halves swapped | 0.0609 |
| [k1zero_default.txt](k1zero_default.txt) | 19 | 1 | `v[1]` = 0 | default | 0.393 |
| [k1zero_swap32_ctr.txt](k1zero_swap32_ctr.txt) | 19 | 1 | `v[1]` = 0 | halves swapped | 0.586 |
| [k5zero_default.txt](k5zero_default.txt) | 19 | 1 | `v[5]` = 0 | default | 0.0329 |
| [k5zero_swap32_ctr.txt](k5zero_swap32_ctr.txt) | 19 | 1 | `v[5]` = 0 | halves swapped | 0.822 |
| [k1eq0_k3low_default.txt](k1eq0_k3low_default.txt) | 19 | 1 | `v[1]` = `v[0]`, upper half of `v[3]` = 0 | default | 0.743 |
| [k1eq0_k3low_swap32_ctr.txt](k1eq0_k3low_swap32_ctr.txt) | 19 | 1 | `v[1]` = `v[0]`, upper half of `v[3]` = 0 | halves swapped | 0.152 |
| [k4k5zero_default.txt](k4k5zero_default.txt) | 19 | 1 | `v[4]` = `v[5]` = 0 | default | 0.083 |
| [k4k5zero_swap32_ctr.txt](k4k5zero_swap32_ctr.txt) | 19 | 1 | `v[4]` = `v[5]` = 0 | halves swapped | 0.207 |
| [18steps_default.txt](18steps_default.txt) | 18 | 1 | as derived | default | 1.91e-13 |
| [18steps_swap32_ctr.txt](18steps_swap32_ctr.txt) | 18 | 1 | as derived | halves swapped | 2.41e-10 |
| [17steps_default.txt](17steps_default.txt) | 17 | 1 | as derived | default | 1.65e-23 (fail at 8.5 × 10^13 bytes) |
| [17steps_swap32_ctr.txt](17steps_swap32_ctr.txt) | 17 | 1 | as derived | halves swapped | 3.78e-20 |
| [17steps_seed2_swap32_ctr.txt](17steps_seed2_swap32_ctr.txt) | 17 | 2 | as derived | halves swapped | 6.55e-30 (fail at 5 × 10^13 bytes) |
| [16steps_default.txt](16steps_default.txt) | 16 | 1 | as derived | default | 3.08e-6 |
| [16steps_swap32_ctr.txt](16steps_swap32_ctr.txt) | 16 | 1 | as derived | halves swapped | 3.84e-6 |
| [17steps_add_default.txt](17steps_add_default.txt) | 17, the 17th op `A0 2` | 1 | as derived | default | 7.1e-26 (fail at 8.5 × 10^13 bytes) |
| [17steps_add_swap32_ctr.txt](17steps_add_swap32_ctr.txt) | 17, the 17th op `A0 2` | 1 | as derived | halves swapped | 5.65e-22 (fail at 4 × 10^13 bytes) |

The kernel passes up to 10^14 bytes with both counter orders, also with the weak keys: those of `v[1]` = 0 and `v[5]` = 0 (probability 2^-32), `v[1]` = `v[0]` with the upper half of `v[3]` zero (2^-48), and `v[4]` = `v[5]` = 0 (2^-64), the ones of the smallest p-values of the BigCrush tests of [search/](../../search) among the weak keys of their probabilities.

With fewer steps, the kernel is detected: the p-values of 17 steps go below 10^-4 at about 10^13 bytes, those of 18 steps at 4 to 6 × 10^13 bytes, and those of 16 steps at 8.5 × 10^13 to 10^14 bytes. 17 and 18 steps are weaker than 16, as the 17th and the 18th ops (`R0 2 24;R0 3 23`) mix into the output `v[0]` (last written by the 16th op) the words `v[2]` and `v[3]`, last written by the 11th and the 13th ops, which are less mixed; the 19th op `A0 1` adds `v[1]`, last written by the 15th op. With the 17th op replaced by an addition of `v[2]` (`A0 2`), the 17 steps fail as well, so the weakness is not of the lack of carries in the xor-rotation; with an xor `X0 2`, the p-values are the same as those of the 17 steps, as a rotation keeps the Hamming weight.

The tools are in [search/](../../search) (`hwd32` by `MELTY2_VERIFY_HWD`). The outputs were made by

```sh
cmake -S search -B search/build -DMELTY2_VERIFY_HWD=ON
cmake --build search/build --target hwd32
MELTY2_KEYMOD=MOD MELTY2_HWD_M=M MELTY2_HWD_SEED=SEED MELTY2_HWD_SWAP=SWAP search/build/hwd32 1e14 --progress --low-pv=1e-20
```

with M = 19, 18, 17 or 16, MOD = `''`, `1=z`, `5=z`, `1=e0,3=a0x0000ffff` or `4=z,5=z` (see [search/keymod.hpp](../../search/keymod.hpp)), and SWAP = 0 (default counter order) or 1 (halves swapped). For the outputs with the 17th op `A0 2`, `hwd32` is built with `-DMELTY2_VERIFY_HWD_STRUCTURE=@FILE`, FILE being the structure `R1 3 7;S2 1;R3 2 18;X1 3;R4 1 4;A3 4;R5 3 16;S0 5;R0 3 19;A1 0;R2 0 26;A0 2;R3 0 10;R0 3 29;R1 0 19;S0 1;A0 2`. The results of the 20-step kernel of the development versions are in the history of the repository before melty2 0.1.
