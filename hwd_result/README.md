# Hamming-weight dependency test results

Outputs of the [Hamming-weight dependency test](https://prng.di.unimi.it/hwd.php) (32bit words, up to 10^14 bytes) for the key of `melty2_init(1, 0, 0, 0)`.

| File | Kernel | Counter order | Final p-value |
|---|---|---|---|
| [default.txt](default.txt) | melty2 (20 steps) | default | 0.863 |
| [swap32_ctr.txt](swap32_ctr.txt) | melty2 (20 steps) | halves swapped | 0.0393 |
| [17steps_default.txt](17steps_default.txt) | first 17 steps | default | 1.42e-20 (fail) |
| [17steps_swap32_ctr.txt](17steps_swap32_ctr.txt) | first 17 steps | halves swapped | 0.381 |

The 17-step kernel is detected by the weight-1 signatures in the default counter order; its p-value goes below 10^-4 at about 3 × 10^13 bytes. The tools are in [search/](../search) (`hwd32` by `MELTY2_VERIFY_HWD`). The outputs were made by

```sh
cmake -S search -B search/build -DMELTY2_VERIFY_HWD=ON -DMELTY2_VERIFY_HWD_STRUCTURE=kMelty2Dev20
cmake --build search/build --target hwd32
MELTY2_HWD_M=M MELTY2_HWD_SEED=1 MELTY2_HWD_SWAP=SWAP search/build/hwd32 1e14 --progress --low-pv=1e-20
```

with M = 20 or 17, and SWAP = 0 (default counter order) or 1 (halves swapped).
