/* u22v1: 19 steps: the user's hand-made 19-op kernel u22v (the order of dependencies of the first 12 ops of
 * orig22, with v[2] += v[4] in place of v[4] += v[2] at op 8) with its rotations tuned by a coordinate descent
 * of the GPU tests (v1 in the records); out: its score was about twice that of a7w
 *
 * 19 steps (9 additions, 10 xor-rotations) on 6 32bit words (192bit key); 33 instructions with the counter
 * injection (53 without a rotation instruction). Returns the output for the key k and the counter ctr.
 *
 * Structure: R1 0 27;A2 1;R3 2 24;A4 3;R5 4 30;A0 5;R2 0 16;A2 4;R1 2 10;A3 1;R3 5 18;A0 3;R1 0 14;A2 1;R3 2 8;A0 3;R3 1 30;R3 0 21;A3 2
 */
#include <stdint.h>

static inline uint32_t rotl32(uint32_t x, int r) { return x << r | x >> (32 - r); }

uint32_t melty2_u22v1(const uint32_t k[6], uint64_t ctr) {
    const uint32_t lo = (uint32_t)ctr, hi = (uint32_t)(ctr >> 32);
    uint32_t v0 = k[0] ^ lo, v1 = k[1] + hi, v2 = k[2] ^ hi, v3 = k[3] + lo, v4 = k[4], v5 = k[5];

    v1 = rotl32(v1 ^ v0, 27);     /*  1: R1 0 27 */
    v2 += v1;                     /*  2: A2 1 */
    v3 = rotl32(v3 ^ v2, 24);     /*  3: R3 2 24 */
    v4 += v3;                     /*  4: A4 3 */
    v5 = rotl32(v5 ^ v4, 30);     /*  5: R5 4 30 */
    v0 += v5;                     /*  6: A0 5 */
    v2 = rotl32(v2 ^ v0, 16);     /*  7: R2 0 16 */
    v2 += v4;                     /*  8: A2 4 */
    v1 = rotl32(v1 ^ v2, 10);     /*  9: R1 2 10 */
    v3 += v1;                     /* 10: A3 1 */
    v3 = rotl32(v3 ^ v5, 18);     /* 11: R3 5 18 */
    v0 += v3;                     /* 12: A0 3 */
    v1 = rotl32(v1 ^ v0, 14);     /* 13: R1 0 14 */
    v2 += v1;                     /* 14: A2 1 */
    v3 = rotl32(v3 ^ v2, 8);      /* 15: R3 2 8 */
    v0 += v3;                     /* 16: A0 3 */
    v3 = rotl32(v3 ^ v1, 30);     /* 17: R3 1 30 */
    v3 = rotl32(v3 ^ v0, 21);     /* 18: R3 0 21 */
    v3 += v2;                     /* 19: A3 2 */
    return v3;
}
