/* s805: 18 steps by the annealing of the differential metric (C18_gr_s805), the lead of the 18-step searches;
 * fails Permutation of BigCrush at 15 steps for keys with a sparse v[3] and for normal keys of some seeds
 *
 * 18 steps (6 additions, 2 xors, 10 xor-rotations) on 6 32bit words (192bit key); 32 instructions with the
 * counter injection (52 without a rotation instruction). Returns the output for the key k and the counter ctr.
 *
 * Structure: R1 0 5;A2 1;R3 2 9;A1 3;R5 1 13;X3 5;A2 3;R4 2 30;R1 4 17;A3 1;R3 4 26;A0 3;R1 0 12;R0 1 25;R3 0 24;R3 0 23;X0 3;A0 2
 */
#include <stdint.h>

static inline uint32_t rotl32(uint32_t x, int r) { return x << r | x >> (32 - r); }

uint32_t melty2_s805(const uint32_t k[6], uint64_t ctr) {
    const uint32_t lo = (uint32_t)ctr, hi = (uint32_t)(ctr >> 32);
    uint32_t v0 = k[0] ^ lo, v1 = k[1] + hi, v2 = k[2] ^ hi, v3 = k[3] + lo, v4 = k[4], v5 = k[5];

    v1 = rotl32(v1 ^ v0, 5);      /*  1: R1 0 5 */
    v2 += v1;                     /*  2: A2 1 */
    v3 = rotl32(v3 ^ v2, 9);      /*  3: R3 2 9 */
    v1 += v3;                     /*  4: A1 3 */
    v5 = rotl32(v5 ^ v1, 13);     /*  5: R5 1 13 */
    v3 ^= v5;                     /*  6: X3 5 */
    v2 += v3;                     /*  7: A2 3 */
    v4 = rotl32(v4 ^ v2, 30);     /*  8: R4 2 30 */
    v1 = rotl32(v1 ^ v4, 17);     /*  9: R1 4 17 */
    v3 += v1;                     /* 10: A3 1 */
    v3 = rotl32(v3 ^ v4, 26);     /* 11: R3 4 26 */
    v0 += v3;                     /* 12: A0 3 */
    v1 = rotl32(v1 ^ v0, 12);     /* 13: R1 0 12 */
    v0 = rotl32(v0 ^ v1, 25);     /* 14: R0 1 25 */
    v3 = rotl32(v3 ^ v0, 24);     /* 15: R3 0 24 */
    v3 = rotl32(v3 ^ v0, 23);     /* 16: R3 0 23 */
    v0 ^= v3;                     /* 17: X0 3 */
    v0 += v2;                     /* 18: A0 2 */
    return v0;
}
