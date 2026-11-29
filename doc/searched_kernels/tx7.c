/* tx7: 18 steps: the user's u22tx (from u22v: the tail of s805, and v[1] updated in place of v[0] at the ops 8
 * and 9, imitating s805, which updates v[1] often in its head) with a subtraction at op 8 and the rotations
 * tuned; normal keys, weak keys of 2^-32 and streams fail completely at 15 steps
 *
 * 18 steps (6 additions, 1 subtraction, 1 xor, 10 xor-rotations) on 6 32bit words (192bit key); 32 instructions
 * with the counter injection (52 without a rotation instruction). Returns the output for the key k and the
 * counter ctr.
 *
 * Structure: R1 0 11;A2 1;R3 2 5;A1 3;R4 1 18;A3 4;R5 3 16;S1 5;R2 1 10;A2 5;R0 2 18;A0 4;R1 0 12;R0 1 25;R3 0 24;R3 0 27;X0 3;A0 2
 */
#include <stdint.h>

static inline uint32_t rotl32(uint32_t x, int r) { return x << r | x >> (32 - r); }

uint32_t melty2_tx7(const uint32_t k[6], uint64_t ctr) {
    const uint32_t lo = (uint32_t)ctr, hi = (uint32_t)(ctr >> 32);
    uint32_t v0 = k[0] ^ lo, v1 = k[1] + hi, v2 = k[2] ^ hi, v3 = k[3] + lo, v4 = k[4], v5 = k[5];

    v1 = rotl32(v1 ^ v0, 11);     /*  1: R1 0 11 */
    v2 += v1;                     /*  2: A2 1 */
    v3 = rotl32(v3 ^ v2, 5);      /*  3: R3 2 5 */
    v1 += v3;                     /*  4: A1 3 */
    v4 = rotl32(v4 ^ v1, 18);     /*  5: R4 1 18 */
    v3 += v4;                     /*  6: A3 4 */
    v5 = rotl32(v5 ^ v3, 16);     /*  7: R5 3 16 */
    v1 -= v5;                     /*  8: S1 5 */
    v2 = rotl32(v2 ^ v1, 10);     /*  9: R2 1 10 */
    v2 += v5;                     /* 10: A2 5 */
    v0 = rotl32(v0 ^ v2, 18);     /* 11: R0 2 18 */
    v0 += v4;                     /* 12: A0 4 */
    v1 = rotl32(v1 ^ v0, 12);     /* 13: R1 0 12 */
    v0 = rotl32(v0 ^ v1, 25);     /* 14: R0 1 25 */
    v3 = rotl32(v3 ^ v0, 24);     /* 15: R3 0 24 */
    v3 = rotl32(v3 ^ v0, 27);     /* 16: R3 0 27 */
    v0 ^= v3;                     /* 17: X0 3 */
    v0 += v2;                     /* 18: A0 2 */
    return v0;
}
