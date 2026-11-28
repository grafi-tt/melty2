#ifndef MELTY2_MELTY2_BULKGEN_SWAP32CTR_H_
#define MELTY2_MELTY2_BULKGEN_SWAP32CTR_H_

/*
 * melty2_gen and melty2_rawblkgen with the lower and upper 32bit of the counter swapped, for the tests of the other
 * counter order (the library melty2_bulkgen_swap32ctr; see CMakeLists.txt). The number for a counter ctr is that of
 * melty2_gen for the counter rotated by 32bit, (ctr << 32 | ctr >> 32), so consecutive counters change the upper
 * 32bit of the counter of melty2_gen.
 */

#include "melty2.h"

#ifdef __cplusplus
extern "C" {
#endif

/**
 * @brief melty2_gen with the halves of the counter swapped.
 */
void melty2_gen_swap32ctr(const melty2_key *key, uint64_t ctr, size_t len, uint32_t *out);

/**
 * @brief melty2_rawblkgen with the halves of the counter swapped.
 */
void melty2_rawblkgen_swap32ctr(const melty2_key *key, uint32_t ctr_lo, uint32_t ctr_hi, uint32_t *out);

#ifdef __cplusplus
}
#endif

#endif  /* MELTY2_MELTY2_BULKGEN_SWAP32CTR_H_ */
