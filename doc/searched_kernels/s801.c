/* s801: 18 steps by the annealing of the differential metric (C18_gr_s801); metric margin 4, but fails the
 * counter-stream tests at 15 steps
 *
 * 18 steps (7 additions, 1 xor, 10 xor-rotations) on 6 32bit words (192bit key); 32 instructions with the
 * counter injection (52 without a rotation instruction). Returns the output for the key k and the counter ctr.
 *
 * Structure: R1 0 5;A2 1;R3 2 10;A1 3;R5 1 13;A3 5;R2 3 22;R1 2 16;X4 2;A4 1;R3 4 10;A0 3;R1 0 20;R0 1 15;A1 0;R2 1 17;R1 2 25;A1 0
 */
#include <stdint.h>

static inline uint32_t rotl32(uint32_t x, int r) { return x << r | x >> (32 - r); }

uint32_t melty2_s801(const uint32_t k[6], uint64_t ctr) {
    const uint32_t lo = (uint32_t)ctr, hi = (uint32_t)(ctr >> 32);
    uint32_t v0 = k[0] ^ lo, v1 = k[1] + hi, v2 = k[2] ^ hi, v3 = k[3] + lo, v4 = k[4], v5 = k[5];

    v1 = rotl32(v1 ^ v0, 5);      /*  1: R1 0 5 */
    v2 += v1;                     /*  2: A2 1 */
    v3 = rotl32(v3 ^ v2, 10);     /*  3: R3 2 10 */
    v1 += v3;                     /*  4: A1 3 */
    v5 = rotl32(v5 ^ v1, 13);     /*  5: R5 1 13 */
    v3 += v5;                     /*  6: A3 5 */
    v2 = rotl32(v2 ^ v3, 22);     /*  7: R2 3 22 */
    v1 = rotl32(v1 ^ v2, 16);     /*  8: R1 2 16 */
    v4 ^= v2;                     /*  9: X4 2 */
    v4 += v1;                     /* 10: A4 1 */
    v3 = rotl32(v3 ^ v4, 10);     /* 11: R3 4 10 */
    v0 += v3;                     /* 12: A0 3 */
    v1 = rotl32(v1 ^ v0, 20);     /* 13: R1 0 20 */
    v0 = rotl32(v0 ^ v1, 15);     /* 14: R0 1 15 */
    v1 += v0;                     /* 15: A1 0 */
    v2 = rotl32(v2 ^ v1, 17);     /* 16: R2 1 17 */
    v1 = rotl32(v1 ^ v2, 25);     /* 17: R1 2 25 */
    v1 += v0;                     /* 18: A1 0 */
    return v1;
}
