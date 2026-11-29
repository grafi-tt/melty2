/* gr10_3: 20 steps by the same annealing (seed 503); rejected: keys with an all-one v[4] fail CollisionOver of
 * BigCrush
 *
 * 20 steps (7 additions, 3 xors, 10 xor-rotations) on 6 32bit words (192bit key); 34 instructions with the
 * counter injection (54 without a rotation instruction). Returns the output for the key k and the counter ctr.
 *
 * Structure: R1 0 7;A2 1;R3 2 9;A4 3;R5 4 13;R4 5 5;R2 4 29;A4 2;R1 4 27;A2 1;R3 2 26;A1 3;R1 4 17;A3 1;X3 0;A3 0;R0 3 20;X1 0;R4 1 29;X4 2
 */
#include <stdint.h>

static inline uint32_t rotl32(uint32_t x, int r) { return x << r | x >> (32 - r); }

uint32_t melty2_gr10_3(const uint32_t k[6], uint64_t ctr) {
    const uint32_t lo = (uint32_t)ctr, hi = (uint32_t)(ctr >> 32);
    uint32_t v0 = k[0] ^ lo, v1 = k[1] + hi, v2 = k[2] ^ hi, v3 = k[3] + lo, v4 = k[4], v5 = k[5];

    v1 = rotl32(v1 ^ v0, 7);      /*  1: R1 0 7 */
    v2 += v1;                     /*  2: A2 1 */
    v3 = rotl32(v3 ^ v2, 9);      /*  3: R3 2 9 */
    v4 += v3;                     /*  4: A4 3 */
    v5 = rotl32(v5 ^ v4, 13);     /*  5: R5 4 13 */
    v4 = rotl32(v4 ^ v5, 5);      /*  6: R4 5 5 */
    v2 = rotl32(v2 ^ v4, 29);     /*  7: R2 4 29 */
    v4 += v2;                     /*  8: A4 2 */
    v1 = rotl32(v1 ^ v4, 27);     /*  9: R1 4 27 */
    v2 += v1;                     /* 10: A2 1 */
    v3 = rotl32(v3 ^ v2, 26);     /* 11: R3 2 26 */
    v1 += v3;                     /* 12: A1 3 */
    v1 = rotl32(v1 ^ v4, 17);     /* 13: R1 4 17 */
    v3 += v1;                     /* 14: A3 1 */
    v3 ^= v0;                     /* 15: X3 0 */
    v3 += v0;                     /* 16: A3 0 */
    v0 = rotl32(v0 ^ v3, 20);     /* 17: R0 3 20 */
    v1 ^= v0;                     /* 18: X1 0 */
    v4 = rotl32(v4 ^ v1, 29);     /* 19: R4 1 29 */
    v4 ^= v2;                     /* 20: X4 2 */
    return v4;
}
