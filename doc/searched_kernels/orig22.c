/* orig22: the original kernel designed by the author (22 steps), the start of the searches; its rotation amounts
 * are borrowed from Daniel J. Bernstein's Salsa20 (7, 9, 13, 18; https://cr.yp.to/snuffle.html) and ChaCha (16,
 * 12, 8, 7; https://cr.yp.to/chacha.html) stream ciphers
 *
 * 22 steps (11 additions, 11 xor-rotations) on 6 32bit words (192bit key); 37 instructions with the counter
 * injection (59 without a rotation instruction). Returns the output for the key k and the counter ctr.
 *
 * Structure: R1 0 7;A2 1;R3 2 9;A4 3;R5 4 13;A0 5;R2 0 18;A4 2;R1 4 16;A3 1;R3 5 12;A0 3;R1 0 8;A2 1;R3 2 7;A3 4;R0 3 9;A1 0;R2 1 13;A3 2;R0 3 18;A0 2
 */
#include <stdint.h>

static inline uint32_t rotl32(uint32_t x, int r) { return x << r | x >> (32 - r); }

uint32_t melty2_orig22(const uint32_t k[6], uint64_t ctr) {
    const uint32_t lo = (uint32_t)ctr, hi = (uint32_t)(ctr >> 32);
    uint32_t v0 = k[0] ^ lo, v1 = k[1] + hi, v2 = k[2] ^ hi, v3 = k[3] + lo, v4 = k[4], v5 = k[5];

    v1 = rotl32(v1 ^ v0, 7);      /*  1: R1 0 7 */
    v2 += v1;                     /*  2: A2 1 */
    v3 = rotl32(v3 ^ v2, 9);      /*  3: R3 2 9 */
    v4 += v3;                     /*  4: A4 3 */
    v5 = rotl32(v5 ^ v4, 13);     /*  5: R5 4 13 */
    v0 += v5;                     /*  6: A0 5 */
    v2 = rotl32(v2 ^ v0, 18);     /*  7: R2 0 18 */
    v4 += v2;                     /*  8: A4 2 */
    v1 = rotl32(v1 ^ v4, 16);     /*  9: R1 4 16 */
    v3 += v1;                     /* 10: A3 1 */
    v3 = rotl32(v3 ^ v5, 12);     /* 11: R3 5 12 */
    v0 += v3;                     /* 12: A0 3 */
    v1 = rotl32(v1 ^ v0, 8);      /* 13: R1 0 8 */
    v2 += v1;                     /* 14: A2 1 */
    v3 = rotl32(v3 ^ v2, 7);      /* 15: R3 2 7 */
    v3 += v4;                     /* 16: A3 4 */
    v0 = rotl32(v0 ^ v3, 9);      /* 17: R0 3 9 */
    v1 += v0;                     /* 18: A1 0 */
    v2 = rotl32(v2 ^ v1, 13);     /* 19: R2 1 13 */
    v3 += v2;                     /* 20: A3 2 */
    v0 = rotl32(v0 ^ v3, 18);     /* 21: R0 3 18 */
    v0 += v2;                     /* 22: A0 2 */
    return v0;
}
