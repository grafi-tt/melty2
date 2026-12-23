/* hyb7595: the kernel of melty2 0.2: the first 8 ops of g1e6618 and the ops 9 to 19 of g2e6784 with the words
 * relabeled (0, 1, 2, 3, 4, 5 of g2e6784 as 4, 0, 5, 3, 1, 2), the best of 341 such hybrids by plans16w (75.95)
 *
 * 19 steps (3 additions, 6 subtractions, 10 xor-rotations) on 6 32bit words (192bit key); 33 instructions with
 * the counter injection (53 without a rotation instruction). Returns the output for the key k and the counter
 * ctr.
 *
 * Structure: R2 3 6;S1 2;R0 1 19;A1 0;R3 1 22;S1 3;R5 1 11;A4 5;R4 1 19;S4 3;R5 4 25;S4 5;R0 4 16;S4 0;R2 4 11;S2 4;R5 2 31;A5 0;R5 2 6
 */
#include <stdint.h>

static inline uint32_t rotl32(uint32_t x, int r) { return x << r | x >> (32 - r); }

uint32_t melty2_hyb7595(const uint32_t k[6], uint64_t ctr) {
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
    v4 = rotl32(v4 ^ v1, 19);     /*  9: R4 1 19 */
    v4 -= v3;                     /* 10: S4 3 */
    v5 = rotl32(v5 ^ v4, 25);     /* 11: R5 4 25 */
    v4 -= v5;                     /* 12: S4 5 */
    v0 = rotl32(v0 ^ v4, 16);     /* 13: R0 4 16 */
    v4 -= v0;                     /* 14: S4 0 */
    v2 = rotl32(v2 ^ v4, 11);     /* 15: R2 4 11 */
    v2 -= v4;                     /* 16: S2 4 */
    v5 = rotl32(v5 ^ v2, 31);     /* 17: R5 2 31 */
    v5 += v0;                     /* 18: A5 0 */
    v5 = rotl32(v5 ^ v2, 6);      /* 19: R5 2 6 */
    return v5;
}
