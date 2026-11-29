/* a7: u22a with the additions and subtractions of ops 8, 14 and 16 flipped and the rotations tuned (the best
 * score); a zero v[5] fails at 16 steps (weak keys of 2^-32, margin 2)
 *
 * 19 steps (5 additions, 4 subtractions, 10 xor-rotations) on 6 32bit words (192bit key); 33 instructions with
 * the counter injection (53 without a rotation instruction). Returns the output for the key k and the counter
 * ctr.
 *
 * Structure: R1 3 7;A2 1;R3 2 30;A1 3;R4 1 20;S3 4;R5 3 16;A0 5;R0 3 30;S1 0;R2 0 26;S0 2;R3 0 5;A0 3;R1 0 19;S0 1;R0 2 24;R0 3 23;A0 1
 */
#include <stdint.h>

static inline uint32_t rotl32(uint32_t x, int r) { return x << r | x >> (32 - r); }

uint32_t melty2_a7(const uint32_t k[6], uint64_t ctr) {
    const uint32_t lo = (uint32_t)ctr, hi = (uint32_t)(ctr >> 32);
    uint32_t v0 = k[0] ^ lo, v1 = k[1] + hi, v2 = k[2] ^ hi, v3 = k[3] + lo, v4 = k[4], v5 = k[5];

    v1 = rotl32(v1 ^ v3, 7);      /*  1: R1 3 7 */
    v2 += v1;                     /*  2: A2 1 */
    v3 = rotl32(v3 ^ v2, 30);     /*  3: R3 2 30 */
    v1 += v3;                     /*  4: A1 3 */
    v4 = rotl32(v4 ^ v1, 20);     /*  5: R4 1 20 */
    v3 -= v4;                     /*  6: S3 4 */
    v5 = rotl32(v5 ^ v3, 16);     /*  7: R5 3 16 */
    v0 += v5;                     /*  8: A0 5 */
    v0 = rotl32(v0 ^ v3, 30);     /*  9: R0 3 30 */
    v1 -= v0;                     /* 10: S1 0 */
    v2 = rotl32(v2 ^ v0, 26);     /* 11: R2 0 26 */
    v0 -= v2;                     /* 12: S0 2 */
    v3 = rotl32(v3 ^ v0, 5);      /* 13: R3 0 5 */
    v0 += v3;                     /* 14: A0 3 */
    v1 = rotl32(v1 ^ v0, 19);     /* 15: R1 0 19 */
    v0 -= v1;                     /* 16: S0 1 */
    v0 = rotl32(v0 ^ v2, 24);     /* 17: R0 2 24 */
    v0 = rotl32(v0 ^ v3, 23);     /* 18: R0 3 23 */
    v0 += v1;                     /* 19: A0 1 */
    return v0;
}
