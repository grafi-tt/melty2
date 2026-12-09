#ifndef MELTY2_MELTY2_INTERNAL_KERNEL_H_
#define MELTY2_MELTY2_INTERNAL_KERNEL_H_

#define melty2_rotl(x, s) ((x) << (s) | (x) >> (32 - (s)))

/* the halves of the counter swapped, for melty2_bulkgen_swap32ctr (see src/CMakeLists.txt) */
#ifdef MELTY2_INTERNAL_SWAP32_CTR
#define MELTY2_INTERNAL_FST(a, b) (b)
#define MELTY2_INTERNAL_SND(a, b) (a)
#else
#define MELTY2_INTERNAL_FST(a, b) (a)
#define MELTY2_INTERNAL_SND(a, b) (b)
#endif

#define melty2_kernel(v, a, b)                                                                                      \
    ((v)[0] ^= MELTY2_INTERNAL_FST(a, b), (v)[1] += MELTY2_INTERNAL_SND(a, b), (v)[2] ^= MELTY2_INTERNAL_SND(a, b), \
     (v)[3] += MELTY2_INTERNAL_FST(a, b), (v)[1] ^= (v)[3], (v)[1] = melty2_rotl((v)[1], 7), (v)[2] -= (v)[1],      \
     (v)[3] ^= (v)[2], (v)[3] = melty2_rotl((v)[3], 18), (v)[1] ^= (v)[3], (v)[4] ^= (v)[1],                        \
     (v)[4] = melty2_rotl((v)[4], 4), (v)[3] += (v)[4], (v)[5] ^= (v)[3], (v)[5] = melty2_rotl((v)[5], 16),         \
     (v)[0] -= (v)[5], (v)[0] ^= (v)[3], (v)[0] = melty2_rotl((v)[0], 19), (v)[1] += (v)[0], (v)[2] ^= (v)[0],      \
     (v)[2] = melty2_rotl((v)[2], 26), (v)[0] += (v)[2], (v)[3] ^= (v)[0], (v)[3] = melty2_rotl((v)[3], 10),        \
     (v)[0] ^= (v)[3], (v)[0] = melty2_rotl((v)[0], 29), (v)[1] ^= (v)[0], (v)[1] = melty2_rotl((v)[1], 19),        \
     (v)[0] -= (v)[1], (v)[0] ^= (v)[2], (v)[0] = melty2_rotl((v)[0], 24), (v)[0] ^= (v)[3],                        \
     (v)[0] = melty2_rotl((v)[0], 23), (v)[0] += (v)[1])

#endif /* MELTY2_MELTY2_INTERNAL_KERNEL_H_ */
