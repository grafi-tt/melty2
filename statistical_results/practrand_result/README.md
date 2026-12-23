# PractRand results

Outputs of [PractRand](https://pracrand.sourceforge.net/) 0.94 (`RNG_test stdin32`, core test set, up to 64GB) for the full 32bit outputs of the kernel of melty2 0.2 (19 steps). The keys are those of `melty2_init(seed, 0, 0, 0)`, and two of them are modified to have structure: the weak keys of probability about 2^-32 of the smallest p-values of the tests of BigCrush on GPU at 16 steps (see [bigcrush_result](../bigcrush_result)). The first line of each file is the structure, the seed and the key modification, as given to the tool.

| File | Seed | Key | Counter order |
|---|---|---|---|
| [seed1_default.txt](seed1_default.txt) | 1 | as derived | default |
| [seed1_swap32_ctr.txt](seed1_swap32_ctr.txt) | 1 | as derived | halves swapped |
| [seed2_default.txt](seed2_default.txt) | 2 | as derived | default |
| [seed2_swap32_ctr.txt](seed2_swap32_ctr.txt) | 2 | as derived | halves swapped |
| [seed1_k4b21_default.txt](seed1_k4b21_default.txt) | 1 | `v[4]` = 2^21 | default |
| [seed1_k4b21_swap32_ctr.txt](seed1_k4b21_swap32_ctr.txt) | 1 | `v[4]` = 2^21 | halves swapped |
| [seed1_k0r2r18_default.txt](seed1_k0r2r18_default.txt) | 1 | `v[0]` = `rotl(v[2], 18)` | default |
| [seed1_k0r2r18_swap32_ctr.txt](seed1_k0r2r18_swap32_ctr.txt) | 1 | `v[0]` = `rotl(v[2], 18)` | halves swapped |

All of them pass up to 64GB. There are 5 "unusual" results in total, the mildest grade, and none graded higher:

| File | Length | Test | p-value |
|---|---|---|---|
| seed1_swap32_ctr.txt | 64GB | [Low1/32]DC6-9x1Bytes-1 | 3.2e-3 |
| seed2_default.txt | 8GB | [Low8/32]BCFN(2+2,13-1,T) | 4.2e-4 |
| seed1_k4b21_swap32_ctr.txt | 1GB | [Low8/32]FPF-14+6/16:all | 1.7e-4 |
| seed1_k4b21_swap32_ctr.txt | 16GB | [Low1/32]Gap-16:B | 3.2e-4 |
| seed1_k0r2r18_swap32_ctr.txt | 8GB | [Low1/32]DC6-9x1Bytes-1 | 2.7e-3 |

None of them recurs at the next length (PractRand tests the outputs from the start at every length), and none grows toward a failure.

The tools are in [search/](../../search). The outputs were made by

```sh
MELTY2_KEYMOD=MOD search/build/practrand --structure=kMelty2 --m=19 --seed=SEED [--swap]
```

(`practrand` built by `MELTY2_VERIFY_PRACTRAND`: the outputs of the kernel to `RNG_test stdin32 -tlmin 512MB -tlmax 64GB -tlfail`) with MOD = `''`, `4=b21` or `0=r2:18` (see [search/keymod.h](../../search/keymod.h)), and `--swap` for the halves of the counter swapped. The results of the kernel of melty2 0.1 and of the 20-step kernel of the development versions are in the history of the repository before melty2 0.2.
