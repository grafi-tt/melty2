# PractRand results

Outputs of [PractRand](https://pracrand.sourceforge.net/) 0.94 (`RNG_test stdin32`, core test set, up to 64GB) for the full 32bit outputs of the kernel of melty2 0.1 (19 steps). The keys are those of `melty2_init(seed, 0, 0, 0)`, and two of them are modified to have structure.

| File | Seed | Key | Counter order |
|---|---|---|---|
| [seed1_default.txt](seed1_default.txt) | 1 | as derived | default |
| [seed1_swap32_ctr.txt](seed1_swap32_ctr.txt) | 1 | as derived | halves swapped |
| [seed2_default.txt](seed2_default.txt) | 2 | as derived | default |
| [seed2_swap32_ctr.txt](seed2_swap32_ctr.txt) | 2 | as derived | halves swapped |
| [seed1_k0zero_default.txt](seed1_k0zero_default.txt) | 1 | `v[0]` = 0 | default |
| [seed1_k0zero_swap32_ctr.txt](seed1_k0zero_swap32_ctr.txt) | 1 | `v[0]` = 0 | halves swapped |
| [seed1_k4ones_default.txt](seed1_k4ones_default.txt) | 1 | `v[4]` = 0xffffffff | default |
| [seed1_k4ones_swap32_ctr.txt](seed1_k4ones_swap32_ctr.txt) | 1 | `v[4]` = 0xffffffff | halves swapped |

All of them pass up to 64GB. There are 8 "unusual" results in total, the mildest grade, and none graded higher:

| File | Length | Test | p-value |
|---|---|---|---|
| seed1_swap32_ctr.txt | 2GB, 8GB | [Low1/32]DC6-9x1Bytes-1 | 1-3.3e-3, 1-5.0e-3 |
| seed1_swap32_ctr.txt | 64GB | [Low8/32]BCFN(2+0,13-0,T) | 4.8e-4 |
| seed2_default.txt | 512MB | [Low8/32]Gap-16:B | 7.7e-4 |
| seed1_k4ones_default.txt | 2GB | [Low8/32]BCFN(2+0,13-1,T) | 1-6.1e-4 |
| seed1_k4ones_default.txt | 32GB, 64GB | [Low8/32]DC6-9x1Bytes-1 | 3.5e-3, 3.9e-3 |
| seed1_k4ones_swap32_ctr.txt | 512MB | [Low1/32]BCFN(2+0,13-5,T) | 1.3e-3 |

The results at two lengths share the outputs up to the shorter length, as PractRand tests the outputs from the start at every length, and none of them grows toward a failure.

The tools are in [search/](../../search). The outputs were made by

```sh
S="R1 3 7;S2 1;R3 2 18;X1 3;R4 1 4;A3 4;R5 3 16;S0 5;R0 3 19;A1 0;R2 0 26;A0 2;R3 0 10;R0 3 29;R1 0 19;S0 1;R0 2 24;R0 3 23;A0 1"
MELTY2_KEYMOD=MOD search/verify/practrand.sh "$S" 19 SEED SWAP
```

(`search/build/gen "$S" 19 SEED SWAP | RNG_test stdin32 -tlmin 512MB -tlmax 64GB -tlfail`, with `gen` built by `MELTY2_VERIFY` and `RNG_test` by `MELTY2_VERIFY_PRACTRAND`) with MOD = `''`, `0=z` or `4=o` (see [search/keymod.hpp](../../search/keymod.hpp)), and SWAP = 0 (default counter order) or 1 (halves swapped). The results of the 20-step kernel of the development versions are in the history of the repository before melty2 0.1.
