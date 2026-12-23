/* g1e6618: a chained structure annealed against the GPU tests with the differential metric as a cut (sa_stat.py
 * --chain --gate 6), from a chained neighbour of au64a annealed by the metric; score 66.18 by plans16; counter
 * streams fail at 16 steps (the Run test)
 *
 * 19 steps (4 additions, 5 subtractions, 10 xor-rotations) on 6 32bit words (192bit key); 33 instructions with
 * the counter injection (53 without a rotation instruction). Returns the output for the key k and the counter
 * ctr.
 *
 * Structure: R2 3 6;S1 2;R0 1 19;A1 0;R3 1 22;S1 3;R5 1 11;A4 5;R4 1 4;S4 5;R2 4 20;A4 2;R3 4 27;A2 3;R2 0 21;S4 2;R3 4 24;S3 4;R3 2 25
 */
#include <stdint.h>

static inline uint32_t rotl32(uint32_t x, int r) { return x << r | x >> (32 - r); }

uint32_t melty2_g1e6618(const uint32_t k[6], uint64_t ctr) {
    const uint32_t lo = (uint32_t)ctr, hi = (uint32_t)(ctr >> 32);
    uint32_t v0 = k[0] ^ lo, v1 = k[1] + hi, v2 = k[2] ^ hi, v3 = k[3] + lo, v4 = k[4], v5 = k[5];

    v2 = rotl32(v2 ^ v3, 6);      /*  1: R2 3 6 */
    v1 -= v2;                     /*  2: S1 2 */
    v0 = rotl32(v0 ^ v1, 19);     /*  3: R0 1 19 */
    v1 += v0;                     /*  4: A1 0 */
    v3 = rotl32(v3 ^ v1, 22);     /*  5: R3 1 22 */
    v1 -= v3;                     /*  6: S1 3 */
    v5 = rotl32(v5 ^ v1, 11);     /*  7: R5 1 11 */
    v4 += v5;                     /*  8: A4 5 */
    v4 = rotl32(v4 ^ v1, 4);      /*  9: R4 1 4 */
    v4 -= v5;                     /* 10: S4 5 */
    v2 = rotl32(v2 ^ v4, 20);     /* 11: R2 4 20 */
    v4 += v2;                     /* 12: A4 2 */
    v3 = rotl32(v3 ^ v4, 27);     /* 13: R3 4 27 */
    v2 += v3;                     /* 14: A2 3 */
    v2 = rotl32(v2 ^ v0, 21);     /* 15: R2 0 21 */
    v4 -= v2;                     /* 16: S4 2 */
    v3 = rotl32(v3 ^ v4, 24);     /* 17: R3 4 24 */
    v3 -= v4;                     /* 18: S3 4 */
    v3 = rotl32(v3 ^ v2, 25);     /* 19: R3 2 25 */
    return v3;
}
