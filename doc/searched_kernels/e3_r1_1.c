/* e3_r1_1: 20 steps with a 160bit key: a 17-step core of five words extended by 3 ops; rejected for its smaller
 * margin (2)
 *
 * 20 steps (6 additions, 4 xors, 10 xor-rotations) on 5 32bit words (160bit key); 34 instructions with the
 * counter injection (54 without a rotation instruction). Returns the output for the key k and the counter ctr.
 *
 * Structure: R1 3 8;R2 1 30;X3 2;R4 3 2;A0 4;R2 0 12;A2 0;R1 2 5;R1 2 24;A3 1;R0 3 15;X2 3;R3 0 6;A2 0;R3 2 28;A3 2;X4 3;R3 1 28;A3 2;X4 3
 */
#include <stdint.h>

static inline uint32_t rotl32(uint32_t x, int r) { return x << r | x >> (32 - r); }

uint32_t melty2_e3_r1_1(const uint32_t k[5], uint64_t ctr) {
    const uint32_t lo = (uint32_t)ctr, hi = (uint32_t)(ctr >> 32);
    uint32_t v0 = k[0] ^ lo, v1 = k[1] + hi, v2 = k[2] ^ hi, v3 = k[3] + lo, v4 = k[4];

    v1 = rotl32(v1 ^ v3, 8);      /*  1: R1 3 8 */
    v2 = rotl32(v2 ^ v1, 30);     /*  2: R2 1 30 */
    v3 ^= v2;                     /*  3: X3 2 */
    v4 = rotl32(v4 ^ v3, 2);      /*  4: R4 3 2 */
    v0 += v4;                     /*  5: A0 4 */
    v2 = rotl32(v2 ^ v0, 12);     /*  6: R2 0 12 */
    v2 += v0;                     /*  7: A2 0 */
    v1 = rotl32(v1 ^ v2, 5);      /*  8: R1 2 5 */
    v1 = rotl32(v1 ^ v2, 24);     /*  9: R1 2 24 */
    v3 += v1;                     /* 10: A3 1 */
    v0 = rotl32(v0 ^ v3, 15);     /* 11: R0 3 15 */
    v2 ^= v3;                     /* 12: X2 3 */
    v3 = rotl32(v3 ^ v0, 6);      /* 13: R3 0 6 */
    v2 += v0;                     /* 14: A2 0 */
    v3 = rotl32(v3 ^ v2, 28);     /* 15: R3 2 28 */
    v3 += v2;                     /* 16: A3 2 */
    v4 ^= v3;                     /* 17: X4 3 */
    v3 = rotl32(v3 ^ v1, 28);     /* 18: R3 1 28 */
    v3 += v2;                     /* 19: A3 2 */
    v4 ^= v3;                     /* 20: X4 3 */
    return v4;
}
