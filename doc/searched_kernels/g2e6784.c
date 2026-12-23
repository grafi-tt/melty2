/* g2e6784: as g1e6618, from a chained neighbour of a7w annealed by the metric; score 67.84 by plans16; weak keys
 * of 2^-48 fail at 17 steps and of 2^-64 at 18 steps (the Run test)
 *
 * 19 steps (2 additions, 7 subtractions, 10 xor-rotations) on 6 32bit words (192bit key); 33 instructions with
 * the counter injection (53 without a rotation instruction). Returns the output for the key k and the counter
 * ctr.
 *
 * Structure: R1 3 18;S0 1;R2 0 22;A0 2;R5 0 24;S0 5;R3 0 18;S0 3;R0 4 19;S0 3;R2 0 25;S0 2;R1 0 16;S0 1;R5 0 11;S5 0;R2 5 31;A2 1;R2 5 6
 */
#include <stdint.h>

static inline uint32_t rotl32(uint32_t x, int r) { return x << r | x >> (32 - r); }

uint32_t melty2_g2e6784(const uint32_t k[6], uint64_t ctr) {
    const uint32_t lo = (uint32_t)ctr, hi = (uint32_t)(ctr >> 32);
    uint32_t v0 = k[0] ^ lo, v1 = k[1] + hi, v2 = k[2] ^ hi, v3 = k[3] + lo, v4 = k[4], v5 = k[5];

    v1 = rotl32(v1 ^ v3, 18);     /*  1: R1 3 18 */
    v0 -= v1;                     /*  2: S0 1 */
    v2 = rotl32(v2 ^ v0, 22);     /*  3: R2 0 22 */
    v0 += v2;                     /*  4: A0 2 */
    v5 = rotl32(v5 ^ v0, 24);     /*  5: R5 0 24 */
    v0 -= v5;                     /*  6: S0 5 */
    v3 = rotl32(v3 ^ v0, 18);     /*  7: R3 0 18 */
    v0 -= v3;                     /*  8: S0 3 */
    v0 = rotl32(v0 ^ v4, 19);     /*  9: R0 4 19 */
    v0 -= v3;                     /* 10: S0 3 */
    v2 = rotl32(v2 ^ v0, 25);     /* 11: R2 0 25 */
    v0 -= v2;                     /* 12: S0 2 */
    v1 = rotl32(v1 ^ v0, 16);     /* 13: R1 0 16 */
    v0 -= v1;                     /* 14: S0 1 */
    v5 = rotl32(v5 ^ v0, 11);     /* 15: R5 0 11 */
    v5 -= v0;                     /* 16: S5 0 */
    v2 = rotl32(v2 ^ v5, 31);     /* 17: R2 5 31 */
    v2 += v1;                     /* 18: A2 1 */
    v2 = rotl32(v2 ^ v5, 6);      /* 19: R2 5 6 */
    return v2;
}
