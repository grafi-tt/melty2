/* a7w21: a7w with the rotation of op 1 changed to 21 by a descent of the score; a zero v[0] and counter streams
 * fail at 16 steps (margin 2)
 *
 * 19 steps (4 additions, 3 subtractions, 1 xor, 11 xor-rotations) on 6 32bit words (192bit key); 34 instructions
 * with the counter injection (56 without a rotation instruction). Returns the output for the key k and the
 * counter ctr.
 *
 * Structure: R1 3 21;S2 1;R3 2 18;X1 3;R4 1 4;A3 4;R5 3 16;S0 5;R0 3 19;A1 0;R2 0 26;A0 2;R3 0 10;R0 3 29;R1 0 19;S0 1;R0 2 24;R0 3 23;A0 1
 */
#include <stdint.h>

static inline uint32_t rotl32(uint32_t x, int r) { return x << r | x >> (32 - r); }

uint32_t melty2_a7w21(const uint32_t k[6], uint64_t ctr) {
    const uint32_t lo = (uint32_t)ctr, hi = (uint32_t)(ctr >> 32);
    uint32_t v0 = k[0] ^ lo, v1 = k[1] + hi, v2 = k[2] ^ hi, v3 = k[3] + lo, v4 = k[4], v5 = k[5];

    v1 = rotl32(v1 ^ v3, 21);     /*  1: R1 3 21 */
    v2 -= v1;                     /*  2: S2 1 */
    v3 = rotl32(v3 ^ v2, 18);     /*  3: R3 2 18 */
    v1 ^= v3;                     /*  4: X1 3 */
    v4 = rotl32(v4 ^ v1, 4);      /*  5: R4 1 4 */
    v3 += v4;                     /*  6: A3 4 */
    v5 = rotl32(v5 ^ v3, 16);     /*  7: R5 3 16 */
    v0 -= v5;                     /*  8: S0 5 */
    v0 = rotl32(v0 ^ v3, 19);     /*  9: R0 3 19 */
    v1 += v0;                     /* 10: A1 0 */
    v2 = rotl32(v2 ^ v0, 26);     /* 11: R2 0 26 */
    v0 += v2;                     /* 12: A0 2 */
    v3 = rotl32(v3 ^ v0, 10);     /* 13: R3 0 10 */
    v0 = rotl32(v0 ^ v3, 29);     /* 14: R0 3 29 */
    v1 = rotl32(v1 ^ v0, 19);     /* 15: R1 0 19 */
    v0 -= v1;                     /* 16: S0 1 */
    v0 = rotl32(v0 ^ v2, 24);     /* 17: R0 2 24 */
    v0 = rotl32(v0 ^ v3, 23);     /* 18: R0 3 23 */
    v0 += v1;                     /* 19: A0 1 */
    return v0;
}
