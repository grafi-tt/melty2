/* or_s806: 18 steps by the annealing from orig22 (C18_or_s806); the strongest by the differential metric (margin
 * 5), but fails the counter-stream tests at 15 steps
 *
 * 18 steps (6 additions, 3 xors, 9 xor-rotations) on 6 32bit words (192bit key); 31 instructions with the
 * counter injection (49 without a rotation instruction). Returns the output for the key k and the counter ctr.
 *
 * Structure: R1 0 7;A2 1;X3 2;R5 3 12;A5 3;R0 5 24;A0 5;X4 0;R1 4 16;A0 1;R3 0 10;A0 3;R2 0 11;R0 2 15;R2 0 2;R2 5 16;X2 4;A2 4
 */
#include <stdint.h>

static inline uint32_t rotl32(uint32_t x, int r) { return x << r | x >> (32 - r); }

uint32_t melty2_or_s806(const uint32_t k[6], uint64_t ctr) {
    const uint32_t lo = (uint32_t)ctr, hi = (uint32_t)(ctr >> 32);
    uint32_t v0 = k[0] ^ lo, v1 = k[1] + hi, v2 = k[2] ^ hi, v3 = k[3] + lo, v4 = k[4], v5 = k[5];

    v1 = rotl32(v1 ^ v0, 7);      /*  1: R1 0 7 */
    v2 += v1;                     /*  2: A2 1 */
    v3 ^= v2;                     /*  3: X3 2 */
    v5 = rotl32(v5 ^ v3, 12);     /*  4: R5 3 12 */
    v5 += v3;                     /*  5: A5 3 */
    v0 = rotl32(v0 ^ v5, 24);     /*  6: R0 5 24 */
    v0 += v5;                     /*  7: A0 5 */
    v4 ^= v0;                     /*  8: X4 0 */
    v1 = rotl32(v1 ^ v4, 16);     /*  9: R1 4 16 */
    v0 += v1;                     /* 10: A0 1 */
    v3 = rotl32(v3 ^ v0, 10);     /* 11: R3 0 10 */
    v0 += v3;                     /* 12: A0 3 */
    v2 = rotl32(v2 ^ v0, 11);     /* 13: R2 0 11 */
    v0 = rotl32(v0 ^ v2, 15);     /* 14: R0 2 15 */
    v2 = rotl32(v2 ^ v0, 2);      /* 15: R2 0 2 */
    v2 = rotl32(v2 ^ v5, 16);     /* 16: R2 5 16 */
    v2 ^= v4;                     /* 17: X2 4 */
    v2 += v4;                     /* 18: A2 4 */
    return v2;
}
