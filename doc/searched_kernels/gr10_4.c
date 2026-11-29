/* gr10_4: the kernel of the development versions (20 steps): simulated annealing of the differential metric from
 * orig22 (sa_gpu 20 504 3000 ORIG22)
 *
 * 20 steps (9 additions, 1 xor, 10 xor-rotations) on 6 32bit words (192bit key); 34 instructions with the
 * counter injection (54 without a rotation instruction). Returns the output for the key k and the counter ctr.
 *
 * Structure: R1 0 5;A2 1;R3 2 9;A1 3;R5 1 13;A3 5;R2 3 30;A4 2;R1 4 17;A4 1;R3 4 25;A0 3;R1 0 5;R0 1 17;A5 0;R3 5 14;A3 2;R0 3 12;X3 0;A3 5
 */
#include <stdint.h>

static inline uint32_t rotl32(uint32_t x, int r) { return x << r | x >> (32 - r); }

uint32_t melty2_gr10_4(const uint32_t k[6], uint64_t ctr) {
    const uint32_t lo = (uint32_t)ctr, hi = (uint32_t)(ctr >> 32);
    uint32_t v0 = k[0] ^ lo, v1 = k[1] + hi, v2 = k[2] ^ hi, v3 = k[3] + lo, v4 = k[4], v5 = k[5];

    v1 = rotl32(v1 ^ v0, 5);      /*  1: R1 0 5 */
    v2 += v1;                     /*  2: A2 1 */
    v3 = rotl32(v3 ^ v2, 9);      /*  3: R3 2 9 */
    v1 += v3;                     /*  4: A1 3 */
    v5 = rotl32(v5 ^ v1, 13);     /*  5: R5 1 13 */
    v3 += v5;                     /*  6: A3 5 */
    v2 = rotl32(v2 ^ v3, 30);     /*  7: R2 3 30 */
    v4 += v2;                     /*  8: A4 2 */
    v1 = rotl32(v1 ^ v4, 17);     /*  9: R1 4 17 */
    v4 += v1;                     /* 10: A4 1 */
    v3 = rotl32(v3 ^ v4, 25);     /* 11: R3 4 25 */
    v0 += v3;                     /* 12: A0 3 */
    v1 = rotl32(v1 ^ v0, 5);      /* 13: R1 0 5 */
    v0 = rotl32(v0 ^ v1, 17);     /* 14: R0 1 17 */
    v5 += v0;                     /* 15: A5 0 */
    v3 = rotl32(v3 ^ v5, 14);     /* 16: R3 5 14 */
    v3 += v2;                     /* 17: A3 2 */
    v0 = rotl32(v0 ^ v3, 12);     /* 18: R0 3 12 */
    v3 ^= v0;                     /* 19: X3 0 */
    v3 += v5;                     /* 20: A3 5 */
    return v3;
}
